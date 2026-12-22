#!/usr/bin/env python
"""Build HOTLCD profiles in reusable ESP-IDF projects outside the checkout."""

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

# This entry point keeps generated files out of the source checkout.
sys.dont_write_bytecode = True
from check_flash_capacity import check_capacity

ROOT = Path(__file__).resolve().parents[1]
WORKSPACE = ROOT.with_name("esp32-hmi-workspace")
MODES = {"hmi": ("H", "n"), "native": ("N", "y")}
SOURCE_SUFFIXES = {".c", ".h", ".cpp", ".hpp", ".cc", ".s", ".S", ".inc", ".ld", ".lf", ".cmake",
                   ".patch", ".py"}
IMAGE_NAMES = {"test.png", "test.jpg", "test.jpeg", "test.bmp"}


def sha256(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def write_json(path, data):
    temporary = path.with_suffix(path.suffix + ".tmp")
    temporary.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    temporary.replace(path)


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


def build_input(path, target):
    if path.as_posix() in {"CMakeLists.txt", "partitions.csv", "sdkconfig.defaults",
                           f"sdkconfig.defaults.{target}", "tools/convert_test_image.py"}:
        return True
    return (len(path.parts) > 1 and path.parts[0] in {"main", "components", "cmake"}
            and not any(part.startswith(".") or part in {"build", "managed_components", "__pycache__"}
                        for part in path.parts)
            and (path.suffix in SOURCE_SUFFIXES or path.name in {"CMakeLists.txt", "idf_component.yml"}
                 or path.name.startswith("Kconfig")
                 or (path.parent.as_posix() == "main/images" and path.name in IMAGE_NAMES)))


def copy_project(dest, target):
    """Synchronize only build inputs, including files Git has yet to track."""
    manifest = dest / "source-inputs.json"
    previous = json.loads(manifest.read_text(encoding="utf-8")) if manifest.is_file() else {}
    paths = [Path(name) for name in
             ("CMakeLists.txt", "partitions.csv", "sdkconfig.defaults",
              f"sdkconfig.defaults.{target}", "tools/convert_test_image.py")]
    for tree in ("main", "components", "cmake"):
        for folder, dirs, files in os.walk(ROOT / tree):
            dirs[:] = [name for name in dirs if not name.startswith(".")
                       and name not in {"build", "managed_components", "__pycache__"}]
            paths.extend(relative for name in files
                         if build_input(relative := (Path(folder) / name).relative_to(ROOT), target))
    records = {}
    changed = []
    removed = []
    for relative in sorted(paths):
        path = ROOT / relative
        if not path.resolve().is_relative_to(ROOT):
            raise ValueError(f"Build input points outside the checkout: {path}")
        output = dest / relative
        if output.resolve() != output:
            raise ValueError(f"Linked build input: {output}")
        digest = sha256(path)
        if not output.is_file() or sha256(output) != digest:
            if output.exists() and relative.as_posix() not in previous:
                raise ValueError(f"Unmanaged input already exists: {output}")
            output.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, output)
            changed.append(relative.as_posix())
        records[relative.as_posix()] = digest
    for name in sorted(previous.keys() - records.keys()):
        relative = Path(name)
        output = dest / relative
        if not build_input(relative, target) or output.resolve() != output:
            raise ValueError(f"Invalid stale build input: {name}")
        if output.is_file():
            if sha256(output) != previous[name]:
                raise ValueError(f"Stale input has local changes: {output}")
            output.unlink()
            removed.append(name)
    if previous != records:
        write_json(manifest, records)
    return {"updated": changed, "removed": removed}


def component_dir(name):
    return name.replace("/", "__")


def seed_components(cache, project, locked):
    for name, entry in locked.items():
        if name == "idf":
            continue
        component = cache / component_dir(name)
        digest = component / ".component_hash"
        output = project / "managed_components" / component.name
        if not output.exists() and digest.is_file() and digest.read_text(encoding="utf-8").strip() == entry["component_hash"]:
            shutil.copytree(component, output)


def verify_resolution(project, build, target, locked, *, integrity=True):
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
        if not integrity:
            continue
        try:
            validate_hashfile_eq_hashdir(folder)
        except Exception as exc:
            raise ValueError(f"Component file integrity check failed for {name}: {exc}") from exc
    return resolved, description


def run_idf(command, action, project, env, result):
    log = project / f"{action}.log"
    argv = [*command, action]
    print(f"[{project.name}] {action} -> {log}", flush=True)
    start = time.monotonic()
    if log.is_file():
        log.replace(project / f"{action}.{time.time_ns()}.log")
    with log.open("wb") as output:
        process = subprocess.run(argv, cwd=project, env=env, stdout=output, stderr=subprocess.STDOUT)
    result[action] = {"command": argv, "exit_code": process.returncode, "log": str(log),
                      "seconds": round(time.monotonic() - start, 3)}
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
    if project.resolve() != project:
        raise ValueError(f"Linked build project: {project}")
    project.mkdir(exist_ok=True)
    lock = project / ".build-profile-lock"
    lock.mkdir()
    try:
        return build_locked_case(project, profile_name, profile, mode, idf, cache, ccache, configure_only)
    finally:
        lock.rmdir()


def build_locked_case(project, profile_name, profile, mode, idf, cache, ccache, configure_only):
    target = profile["target"]
    build = project / "b"
    config_path = project / "sdkconfig"
    expected = dict(profile["defaults"], CONFIG_DISPLAY_TEST_DEMO=MODES[mode][1])
    result = {"case": project.name, "profile": profile_name, "mode": mode, "target": target,
              "output": str(project), "requested": expected}
    owned = False
    try:
        if expected.get("CONFIG_DISPLAY_INTERFACE_MIPI") == "y" and target == "esp32s3":
            raise ValueError("ESP32-S3 does not support MIPI DSI.")
        state_path = project / "profile-state.json"
        state = json.loads(state_path.read_text(encoding="utf-8")) if state_path.is_file() else {}
        if not state and any(p.name != ".build-profile-lock" for p in project.iterdir()):
            raise ValueError(f"Refusing to adopt an unmanaged build directory: {project}")
        idf_version = subprocess.check_output([sys.executable, str(idf / "tools/idf.py"), "--version"],
                                              text=True).strip()
        identity = {"project": str(project), "build": str(build), "profile": profile_name,
                    "mode": mode, "target": target, "idf_path": str(idf), "idf_version": idf_version}
        if state and state["identity"] != identity:
            raise ValueError(f"Build identity changed in {project}; use a fresh --output for this profile.")
        cmake_cache = build / "CMakeCache.txt"
        if cmake_cache.is_file():
            roots = dict(re.findall(r"(?m)^(CMAKE_HOME_DIRECTORY|CMAKE_CACHEFILE_DIR):INTERNAL=(.+)$",
                                    cmake_cache.read_text(encoding="utf-8")))
            if (Path(roots.get("CMAKE_HOME_DIRECTORY", "")).resolve() != project
                    or Path(roots.get("CMAKE_CACHEFILE_DIR", "")).resolve() != build):
                raise ValueError(f"CMake cache belongs to a different directory: {build}")
        description_file = build / "project_description.json"
        if description_file.is_file():
            cached = json.loads(description_file.read_text(encoding="utf-8"))
            if (Path(cached["project_path"]).resolve() != project
                    or Path(cached["build_dir"]).resolve() != build or cached["target"] != target):
                raise ValueError(f"CMake cache belongs to a different project: {build}")
            compiler = Path(cached["c_compiler"])
            available = shutil.which(compiler.name)
            if available and Path(available).resolve() != compiler.resolve():
                raise ValueError(f"Active compiler differs from the cached compiler in {build}.")
            version = subprocess.check_output([str(compiler), "--version"], text=True).splitlines()[0]
            if state.get("compiler", version) != version:
                raise ValueError(f"Compiler version changed in {build}; use a fresh --output for this profile.")
        for p in (build, config_path, project / "managed_components", project / "dependencies.lock",
                  project / "profile.defaults", state_path):
            if p.resolve() != p:
                raise ValueError(f"Linked build state: {p}")
        input_lock = ROOT / "profiles/locks" / f"{profile.get('lock', target)}.lock"
        locked = lock_entries(input_lock, target)
        lock_hash = sha256(input_lock)
        defaults_hashes = {p.name: sha256(p) for p in (ROOT / "sdkconfig.defaults",
                                                       ROOT / f"sdkconfig.defaults.{target}")}
        settings = {"requested": expected, "input_lock": lock_hash,
                    "defaults": defaults_hashes, "ccache": ccache}
        previous_settings = state.get("settings")
        clean_config = (config_path.is_file() and state.get("config_hash") == sha256(config_path))
        config_changed = not clean_config or previous_settings != settings
        if not state:
            write_json(state_path, {"identity": identity})
        owned = True
        manifest = project / "source-inputs.json"
        prior_inputs = set(json.loads(manifest.read_text(encoding="utf-8"))) if manifest.is_file() else set()
        result["sync"] = copy_project(project, target)
        topology_changed = bool(result["sync"]["removed"] or set(result["sync"]["updated"]) - prior_inputs)
        resolved_lock = project / "dependencies.lock"
        if not resolved_lock.is_file() or lock_entries(resolved_lock, target) != locked:
            shutil.copyfile(input_lock, resolved_lock)
            config_changed = True
        seed_components(cache, project, locked)
        defaults = project / "profile.defaults"
        desired = "".join(f"{key}={value}\n" for key, value in expected.items())
        if not defaults.is_file() or defaults.read_text(encoding="utf-8") != desired:
            defaults.write_text(desired, encoding="utf-8")
            config_changed = True
        if config_changed and config_path.is_file():
            config_path.replace(project / f"sdkconfig.previous-{time.time_ns()}")
        env = dict(os.environ, IDF_TARGET=target, IDF_COMPONENT_CHECK_NEW_VERSION="0",
                   IDF_COMPONENT_CACHE_PATH=str(WORKSPACE / "cache" / "components"),
                   IDF_COMPONENT_CONSTRAINTS=";".join(f"{name}=={entry['version']}"
                                                     for name, entry in locked.items() if name != "idf"),
                   PYTHONUTF8="1", PYTHONDONTWRITEBYTECODE="1")
        env.pop("IDF_COMPONENT_CONSTRAINT_FILES", None)
        command = [sys.executable, str(idf / "tools/idf.py")]
        if ccache:
            env["CCACHE_DIR"] = str(WORKSPACE / "cache" / "ccache")
            command.append("--ccache")
        command += ["-B", str(build), "-D", f"IDF_TARGET={target}",
                    "-D", f"SDKCONFIG={config_path}",
                    "-D", "SDKCONFIG_DEFAULTS=sdkconfig.defaults;profile.defaults"]
        requested = dict(expected, CONFIG_IDF_TARGET=f'"{target}"')
        if config_changed or topology_changed or not description_file.is_file() or configure_only:
            run_idf(command, "reconfigure", project, env, result)
            verify_config(config_path, requested)
            _, description = verify_resolution(project, build, target, locked, integrity=False)
            compiler_version = subprocess.check_output([description["c_compiler"], "--version"],
                                                       text=True).splitlines()[0]
            state = {"identity": identity, "settings": settings, "compiler": compiler_version,
                     "config_hash": sha256(config_path)}
            write_json(state_path, state)
        else:
            verify_config(config_path, requested)
            verify_resolution(project, build, target, locked, integrity=False)
        if not configure_only:
            run_idf(command, "build", project, env, result)
        verify_config(config_path, requested)
        result["dependencies"], description = verify_resolution(project, build, target, locked)
        result["idf"] = description["git_revision"]
        result["compiler"] = state["compiler"]
        state["config_hash"] = sha256(config_path)
        write_json(state_path, state)
        if not configure_only:
            run_idf(command, "size", project, env, result)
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
        if owned:
            write_json(project / "result.json", result)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_mutually_exclusive_group(required=True)
    actions.add_argument("--list", action="store_true", help="list available profiles")
    actions.add_argument("--profile", help="build one hardware profile")
    actions.add_argument("--all", action="store_true", help="build all profiles in both modes")
    parser.add_argument("--mode", choices=MODES, help="mode for --profile (default: hmi)")
    parser.add_argument("--output", type=Path, default=WORKSPACE / "builds",
                        help="isolated build root (default: sibling esp32-hmi-workspace/builds)")
    parser.add_argument("--component-cache", type=Path, default=ROOT / "managed_components",
                        help="read-only directory of previously downloaded managed components")
    parser.add_argument("--ccache", action=argparse.BooleanOptionalAction, default=True,
                        help="use the shared workspace compiler cache (enabled by default)")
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
        output.mkdir(parents=True, exist_ok=True)
        cache = args.component_cache.resolve()
        results = [build_case(output / case, name, profile, mode, idf, cache, args.ccache, args.configure_only)
                   for name, profile, mode, case in jobs]
        write_json(output / ("summary.json" if args.all else f"summary-{ids[0]}.json"), results)
        return 0 if all(result["ok"] for result in results) else 1
    except (OSError, ValueError, KeyError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
