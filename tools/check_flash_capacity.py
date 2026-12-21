"""Check the generated flash images against the ESP-IDF binary partition table."""

import importlib.util
import json
import re


def check_capacity(build, idf, warn_at=90):
    spec = importlib.util.spec_from_file_location(
        "gen_esp32part", idf / "components/partition_table/gen_esp32part.py"
    )
    partition_tool = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(partition_tool)

    flash = json.loads((build / "flasher_args.json").read_text(encoding="utf-8"))
    settings = flash["flash_settings"]
    size = re.fullmatch(r"(\d+)(KB|MB)", settings["flash_size"], re.IGNORECASE)
    if not size:
        raise ValueError("Generated Flash size must be a fixed KB or MB value.")
    flash_bytes = int(size[1]) * (1024 if size[2].upper() == "KB" else 1024**2)
    images = {int(address, 0): name for address, name in flash["flash_files"].items()}
    if len(images) != len(flash["flash_files"]):
        raise ValueError("Duplicate Flash image addresses.")

    def image_offset(key):
        address = int(flash[key]["offset"], 0)
        if images.get(address) != flash[key]["file"]:
            raise ValueError(f"{key}: image or address differs from the Flash manifest.")
        return address

    def image_path(name):
        path = (build / name).resolve()
        if not path.is_relative_to(build.resolve()) or not path.is_file():
            raise ValueError(f"Missing or invalid build image: {name}")
        return path

    boot_offset = image_offset("bootloader")
    table_offset = image_offset("partition-table")
    app_offset = image_offset("app")
    image_addr = image_offset("lcd_image")
    if not 0 <= boot_offset < table_offset or table_offset % partition_tool.PARTITION_TABLE_SIZE:
        raise ValueError("Invalid bootloader region or partition-table address.")
    partition_tool.offset_part_table = table_offset
    partition_tool.primary_bootloader_offset = boot_offset
    try:
        table = partition_tool.PartitionTable.from_binary(image_path(images[table_offset]).read_bytes())
        table.verify()
        table.verify_size_fits(flash_bytes)
    except partition_tool.InputError as exc:
        raise ValueError(f"Invalid binary partition table: {exc}") from exc

    partitions = {part.offset: part for part in table}
    app = partitions.get(app_offset)
    lcd_image = partitions.get(image_addr)
    if not app or app.type != partition_tool.APP_TYPE:
        raise ValueError("Application Flash address does not select an app partition.")
    if not lcd_image or lcd_image.type != partition_tool.DATA_TYPE or lcd_image.name != "lcd_image":
        raise ValueError("LCD image Flash address does not select the lcd_image data partition.")

    rows = []

    def check(name, offset, used, limit):
        if limit <= 0:
            raise ValueError(f"{name}: invalid capacity {limit} B.")
        remaining = limit - used
        percent = 100 * used / limit
        severity = "error" if remaining < 0 else "warning" if percent >= warn_at else "ok"
        rows.append(dict(name=name, offset=offset, used=used, capacity=limit, remaining=remaining,
                         percent=round(percent, 3), severity=severity))

    for offset, name in sorted(images.items()):
        if offset == boot_offset:
            label, limit = "bootloader", table_offset - boot_offset
        elif offset == table_offset:
            label, limit = "partition-table", partition_tool.PARTITION_TABLE_SIZE
        elif offset in partitions:
            label, limit = partitions[offset].name, partitions[offset].size
        else:
            raise ValueError(f"{name}: no partition starts at 0x{offset:x}.")
        check(label, offset, image_path(name).stat().st_size, limit)
    check("flash-layout", 0, max(table.flash_size(), table_offset + partition_tool.PARTITION_TABLE_SIZE),
          flash_bytes)
    return {"flash_settings": settings, "warning_percent": warn_at, "regions": rows,
            "partitions": [{"name": part.name, "offset": part.offset, "size": part.size,
                            "type": part.type, "subtype": part.subtype} for part in table],
            "ok": all(row["severity"] != "error" for row in rows)}
