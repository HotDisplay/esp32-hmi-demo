#!/usr/bin/env python
"""Build HOTLCD profiles in fresh ESP-IDF projects outside the checkout."""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

# This entry point keeps generated files out of the source checkout.
sys.dont_write_bytecode = True
from check_flash_capacity import check_capacity

ROOT = Path(__file__).resolve().parents[1]
MODES = {"hmi": ("H", "n"), "native": ("N", "y")}
SOURCE_SUFFIXES = {".c", ".h", ".cpp", ".hpp", ".cc", ".s", ".S", ".inc", ".ld", ".lf", ".cmake",
                   ".patch", ".py"}
IMAGE_NAMES = {"test.png", "test.jpg", "test.jpeg", "test.bmp"}


def sha256(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def write_json(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def read_config(path):
    config = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if match := re.fullmatch(r"(CONFIG_\w+)=(.*)", line):
            config[match[1]] = match[2]
        elif match := re.fullmatch(r"# (CONFIG_\w+) is not set", line):
            config[match[1]] = "n"
    return config


def lock_entries(path, target):
    import yaml

    lock = yaml.safe_load(path.read_text(encoding="utf-8"))
    if lock["target"] != target:
        raise ValueError(f"{path.name}: expected dependency lock for {target}.")
    return {name: {"version": entry["version"], "component_hash": entry.get("component_hash")}
            for name, entry in lock["dependencies"].items()}


def copy_project(dest, target):
    """Copy build inputs from disk, including source files Git has yet to track."""
    paths = [ROOT / name for name in
             ("CMakeLists.txt", "partitions.csv", "sdkconfig.defaults",
              f"sdkconfig.defaults.{target}", "tools/convert_test_image.py")]
    for tree in ("main", "components", "cmake"):
        for folder, dirs, files in os.walk(ROOT / tree):
            dirs[:] = [name for name in dirs if not name.startswith(".")
                       and name not in {"build", "managed_components", "__pycache__"}]
            for name in files:
                path = Path(folder) / name
                if (not name.startswith(".") and
                    (path.suffix in SOURCE_SUFFIXES or name in {"CMakeLists.txt", "idf_component.yml"}
                     or name.startswith("Kconfig")
                     or (path.parent == ROOT / "main/images" and name in IMAGE_NAMES))):
                    paths.append(path)
    records = {}
    for path in sorted(paths):
        if not path.resolve().is_relative_to(ROOT):
            raise ValueError(f"Build input points outside the checkout: {path}")
        relative = path.relative_to(ROOT)
        output = dest / relative
        output.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, output)
        records[relative.as_posix()] = sha256(output)
    write_json(dest / "source-inputs.json", records)


def component_dir(name):
    return name.replace("/", "__")


def seed_components(cache, project, locked):
    for name, entry in locked.items():
        if name == "idf":
            continue
        component = cache / component_dir(name)
        digest = component / ".component_hash"
        if digest.is_file() and digest.read_text(encoding="utf-8").strip() == entry["component_hash"]:
            shutil.copytree(component, project / "managed_components" / component.name)


def verify_resolution(project, build, target, locked):
    import yaml
    from idf_component_tools.hash_tools.validate import validate_hashfile_eq_hashdir

    resolved = lock_entries(project / "dependencies.lock", target)
    drift = sorted(name for name in resolved.keys() | locked.keys()
                   if resolved.get(name) != locked.get(name))
    if drift:
        raise ValueError("Dependency version, hash or membership differs from the target lock: "
                         + ", ".join(drift))
    description = json.loads((build / "project_description.json").read_text(encoding="utf-8"))
    if description["target"] != target:
        raise ValueError(f"ESP-IDF configured {description['target']}, expected {target}.")
    actual = {Path(path).resolve() for path in description["build_component_paths"] if path}
    for name, entry in resolved.items():
        if name == "idf":
            continue
        folder = project / "managed_components" / component_dir(name)
        manifest = yaml.safe_load((folder / "idf_component.yml").read_text(encoding="utf-8"))
        digest = (folder / ".component_hash").read_text(encoding="utf-8").strip()
        if folder.resolve() not in actual or manifest["version"] != entry["version"] or digest != entry["component_hash"]:
            raise ValueError(f"Configured component {name} does not match the resolved lock.")
        try:
            validate_hashfile_eq_hashdir(folder)
        except Exception as exc:
            raise ValueError(f"Component file integrity check failed for {name}: {exc}") from exc
    return resolved, description


def run_idf(command, action, project, env, result):
    log = project / f"{action}.log"
    argv = [*command, action]
    print(f"[{project.name}] {action} -> {log}", flush=True)
    with log.open("wb") as output:
        process = subprocess.run(argv, cwd=project, env=env, stdout=output, stderr=subprocess.STDOUT)
    result[action] = {"command": argv, "exit_code": process.returncode, "log": str(log)}
    if process.returncode:
        raise ValueError(f"idf.py {action} failed with exit {process.returncode}. See {log}")


def verify_config(path, expected):
    config = read_config(path)
    differences = [f"{key}: expected {value}, got {config.get(key, '<unset>')}"
                   for key, value in expected.items()
                   if config.get(key) != value and not (value == "n" and key not in config)]
    if differences:
        raise ValueError("Kconfig rejected or changed requested values:\n  " + "\n  ".join(differences))


def build_case(project, profile_name, profile, mode, idf, cache, ccache, configure_only):
    project.mkdir()
    target = profile["target"]
    build = project / "b"
    config_path = project / "sdkconfig"
    expected = dict(profile["defaults"], CONFIG_DISPLAY_TEST_DEMO=MODES[mode][1])
    result = {"case": project.name, "profile": profile_name, "mode": mode, "target": target,
              "output": str(project), "requested": expected}
    try:
        if expected.get("CONFIG_DISPLAY_INTERFACE_MIPI") == "y" and target == "esp32s3":
            raise ValueError("ESP32-S3 does not support MIPI DSI.")
        copy_project(project, target)
        lock = ROOT / "profiles/locks" / f"{profile.get('lock', target)}.lock"
        locked = lock_entries(lock, target)
        shutil.copyfile(lock, project / "dependencies.lock")
        seed_components(cache, project, locked)
        (project / "profile.defaults").write_text(
            "".join(f"{key}={value}\n" for key, value in expected.items()), encoding="utf-8"
        )
        env = dict(os.environ, IDF_TARGET=target, IDF_COMPONENT_CHECK_NEW_VERSION="0",
                   IDF_COMPONENT_CACHE_PATH=str(project.parent / "component-cache"),
                   IDF_COMPONENT_CONSTRAINTS=";".join(f"{name}=={entry['version']}"
                                                     for name, entry in locked.items() if name != "idf"),
                   PYTHONUTF8="1", PYTHONDONTWRITEBYTECODE="1")
        env.pop("IDF_COMPONENT_CONSTRAINT_FILES", None)
        command = [sys.executable, str(idf / "tools/idf.py")]
        if ccache:
            env["CCACHE_DIR"] = str(project.parent / "ccache")
            command.append("--ccache")
        command += ["-B", str(build), "-D", f"IDF_TARGET={target}",
                    "-D", f"SDKCONFIG={config_path}",
                    "-D", "SDKCONFIG_DEFAULTS=sdkconfig.defaults;profile.defaults"]
        requested = dict(expected, CONFIG_IDF_TARGET=f'"{target}"')
        run_idf(command, "reconfigure", project, env, result)
        verify_config(config_path, requested)
        resolved, description = verify_resolution(project, build, target, locked)
        result["dependencies"] = resolved
        result["idf"] = description["git_revision"]
        result["compiler"] = subprocess.check_output(
            [description["c_compiler"], "--version"], cwd=project, env=env, text=True
        ).splitlines()[0]
        if not configure_only:
            run_idf(command, "build", project, env, result)
            run_idf(command, "size", project, env, result)
            verify_config(config_path, requested)
            result["dependencies"], _ = verify_resolution(project, build, target, locked)
            capacity = check_capacity(build, idf)
            result["capacity"] = capacity
            for row in capacity["regions"]:
                print("{severity}: {name} {used}/{capacity} B ({percent:.2f}%), "
                      "{remaining} B remaining".format(**row), flush=True)
            flash = json.loads((build / "flasher_args.json").read_text(encoding="utf-8"))
            artifacts = [build / name for name in flash["flash_files"].values()]
            artifacts += [build / "flasher_args.json", build / description["app_elf"]]
            result["artifacts"] = {
                path.relative_to(project).as_posix(): {"bytes": path.stat().st_size, "sha256": sha256(path)}
                for path in artifacts
            }
            result["patched_sources"] = {
                path.relative_to(build).as_posix(): sha256(path)
                for path in sorted((build / "component_patches").glob("*/*.c"))
            }
            if not capacity["ok"]:
                raise ValueError("One or more Flash images exceed the permitted capacity.")
        result["ok"] = True
    except (OSError, ValueError, KeyError, subprocess.SubprocessError, ImportError) as exc:
        result.update(ok=False, error=str(exc))
        print(f"[{project.name}] error: {exc}", file=sys.stderr, flush=True)
    finally:
        if config_path.is_file():
            result["effective_config"] = {"path": str(config_path), "sha256": sha256(config_path)}
        resolved_lock = project / "dependencies.lock"
        if resolved_lock.is_file():
            result["resolved_lock"] = {"path": str(resolved_lock), "sha256": sha256(resolved_lock)}
        write_json(project / "result.json", result)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_mutually_exclusive_group(required=True)
    actions.add_argument("--list", action="store_true", help="list available profiles")
    actions.add_argument("--profile", help="build one hardware profile")
    actions.add_argument("--all", action="store_true", help="build all profiles in both modes")
    parser.add_argument("--mode", choices=MODES, help="mode for --profile (default: hmi)")
    parser.add_argument("--output", type=Path, help="new output directory outside the checkout")
    parser.add_argument("--component-cache", type=Path, default=ROOT / "managed_components",
                        help="read-only directory of previously downloaded managed components")
    parser.add_argument("--ccache", action="store_true", help="enable ccache inside the output directory")
    parser.add_argument("--configure-only", action="store_true", help="resolve and validate without compiling")
    args = parser.parse_args()
    try:
        profiles = {file.stem: json.loads(file.read_text(encoding="utf-8"))
                    for file in sorted((ROOT / "profiles").glob("*.json"))}
        if args.list:
            for name, profile in profiles.items():
                print(f"{name}: {profile['target']} | {profile['description']}")
            return 0
        if not profiles or (args.profile and args.profile not in profiles):
            parser.error(f"unknown profile {args.profile!r}; use --list")
        if args.all and args.mode:
            parser.error("--all already builds both modes")
        if not args.output:
            parser.error("--output is required")
        output = args.output.resolve()
        if output.is_relative_to(ROOT):
            parser.error("--output must be outside the source checkout")
        idf = Path(os.environ.get("IDF_PATH", "")).resolve()
        if not (idf / "tools/idf.py").is_file():
            parser.error("activate the ESP-IDF Python environment before building")
        selected = profiles.items() if args.all else [(args.profile, profiles[args.profile])]
        jobs = [(name, profile, mode, profile["case_prefix"] + MODES[mode][0])
                for name, profile in selected for mode in (MODES if args.all else [args.mode or "hmi"])]
        ids = [job[3] for job in jobs]
        if len(set(ids)) != len(ids) or any(not re.fullmatch(r"[A-Za-z0-9_-]+", case) for case in ids):
            parser.error("profile case prefixes must form unique directory names")
        output.mkdir(parents=True)
        cache = args.component_cache.resolve()
        results = [build_case(output / case, name, profile, mode, idf, cache, args.ccache, args.configure_only)
                   for name, profile, mode, case in jobs]
        write_json(output / "summary.json", results)
        return 0 if all(result["ok"] for result in results) else 1
    except (OSError, ValueError, KeyError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
