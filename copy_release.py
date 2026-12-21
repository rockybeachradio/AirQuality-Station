Import("env")

import hashlib
import json
import os
import re
import shutil
import subprocess

# ESP32-C6 flash map verified from partitions.csv and PlatformIO factory image:
#   bootloader.bin  @ 0x0000
#   partitions.bin  @ 0x8000  (32768)
#   boot_app0.bin   @ 0xe000  (57344)
#   firmware.bin    @ 0x10000 (65536)
BOOTLOADER_OFFSET = 0x0
PARTITIONS_OFFSET = 0x8000
BOOT_APP0_OFFSET = 0xE000
APP_OFFSET = 0x10000


def _read_fw_version(project_dir):
    config_path = os.path.join(project_dir, "include", "config.h")
    version = "unknown"
    if os.path.exists(config_path):
        with open(config_path, "r", encoding="utf-8", errors="replace") as handle:
            for line in handle:
                match = re.search(r'#define\s+FW_VERSION\s+"([^"]+)"', line)
                if match:
                    version = match.group(1)
                    break
    return version


def _version_tag(version):
    return version if version.startswith("v") else "v" + version


def _sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _md5(path):
    digest = hashlib.md5()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _find_boot_app0(env, build_dir):
    candidates = [
        os.path.join(build_dir, "boot_app0.bin"),
        os.path.join(
            env.PioPlatform().get_package_dir("framework-arduinoespressif32") or "",
            "tools",
            "partitions",
            "boot_app0.bin",
        ),
    ]
    for path in candidates:
        if path and os.path.exists(path):
            return path
    return None


def _find_esptool(env):
    package_dir = env.PioPlatform().get_package_dir("tool-esptoolpy")
    if not package_dir:
        return None
    for name in ("esptool.py", "esptool"):
        path = os.path.join(package_dir, name)
        if os.path.exists(path):
            return path
    return None


def _copy_if_present(src, dst, label):
    if not os.path.exists(src):
        print("copy_release: WARNING %s not found at %s" % (label, src))
        return False
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)
    print("copy_release: -> %s (%d bytes)" % (dst, os.path.getsize(dst)))
    return True


def _update_manifest(project_dir, version_tag):
    manifest_path = os.path.join(project_dir, "manifest.json")
    if os.path.exists(manifest_path):
        with open(manifest_path, "r", encoding="utf-8") as handle:
            manifest = json.load(handle)
    else:
        manifest = {
            "name": "AirQuality Station",
            "new_install_prompt_erase": True,
            "builds": [
                {
                    "chipFamily": "ESP32-C6",
                    "parts": [
                        {"path": "webflasher/bootloader.bin", "offset": BOOTLOADER_OFFSET},
                        {"path": "webflasher/partitions.bin", "offset": PARTITIONS_OFFSET},
                        {"path": "webflasher/boot_app0.bin", "offset": BOOT_APP0_OFFSET},
                        {"path": "webflasher/AirQualityStation.bin", "offset": APP_OFFSET},
                    ],
                }
            ],
        }
    manifest["name"] = "AirQuality Station"
    manifest["version"] = version_tag
    manifest["new_install_prompt_erase"] = True
    with open(manifest_path, "w", encoding="utf-8") as handle:
        json.dump(manifest, handle, indent=2)
        handle.write("\n")
    print("copy_release: manifest.json version -> %s" % version_tag)
    return manifest_path


def _update_version_json(project_dir, version_tag, firmware_path):
    version_path = os.path.join(project_dir, "version.json")
    payload = {}
    if os.path.exists(version_path):
        with open(version_path, "r", encoding="utf-8") as handle:
            payload = json.load(handle)
    size = os.path.getsize(firmware_path) if os.path.exists(firmware_path) else 0
    sha = _sha256(firmware_path) if os.path.exists(firmware_path) else ""
    payload["stable"] = version_tag
    payload["prerelease"] = version_tag
    payload["stable_sha256"] = sha
    payload["prerelease_sha256"] = sha
    payload["stable_size"] = size
    payload["prerelease_size"] = size
    payload["url"] = "https://github.com/rockybeachradio/AirQuality-Station/releases/latest"
    with open(version_path, "w", encoding="utf-8") as handle:
        json.dump(payload, handle, indent=2)
        handle.write("\n")
    print("copy_release: version.json -> %s (%d bytes)" % (version_tag, size))


def _update_index_version(project_dir, version_tag):
    index_path = os.path.join(project_dir, "index.html")
    if not os.path.exists(index_path):
        return
    with open(index_path, "r", encoding="utf-8") as handle:
        html = handle.read()
    updated = re.sub(
        r'(<div class="version">Firmware )v?[^<&]+',
        r"\1" + version_tag,
        html,
        count=1,
    )
    if updated != html:
        with open(index_path, "w", encoding="utf-8") as handle:
            handle.write(updated)
        print("copy_release: index.html version -> %s" % version_tag)


def _merge_factory(env, bootloader, partitions, boot_app0, firmware, output_path):
    esptool = _find_esptool(env)
    python = env.subst("$PYTHONEXE")
    if not esptool:
        print("copy_release: WARNING esptool not found, skip firmware.factory.bin")
        return False

    cmd = [
        python,
        esptool,
        "--chip",
        "esp32c6",
        "merge_bin",
        "-o",
        output_path,
        "--flash_mode",
        "dio",
        "--flash_freq",
        "80m",
        "--flash_size",
        "8MB",
        hex(BOOTLOADER_OFFSET),
        bootloader,
        hex(PARTITIONS_OFFSET),
        partitions,
        hex(BOOT_APP0_OFFSET),
        boot_app0,
        hex(APP_OFFSET),
        firmware,
    ]
    print("copy_release: " + " ".join(cmd))
    try:
        subprocess.check_call(cmd)
        print("copy_release: -> %s (%d bytes)" % (output_path, os.path.getsize(output_path)))
        return True
    except (subprocess.CalledProcessError, OSError) as exc:
        print("copy_release: WARNING merge_bin failed: %s" % exc)
        return False


def copy_release_files(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    project_dir = env.subst("$PROJECT_DIR")
    version = _read_fw_version(project_dir)
    version_tag = _version_tag(version)
    print("copy_release: version = %s" % version)

    webflasher_dir = os.path.join(project_dir, "webflasher")
    release_dir = os.path.join(project_dir, "releases", version)
    os.makedirs(webflasher_dir, exist_ok=True)
    os.makedirs(release_dir, exist_ok=True)

    bootloader = os.path.join(build_dir, "bootloader.bin")
    partitions = os.path.join(build_dir, "partitions.bin")
    firmware = os.path.join(build_dir, "firmware.bin")
    boot_app0 = _find_boot_app0(env, build_dir)

    copies = [
        (bootloader, "bootloader.bin"),
        (partitions, "partitions.bin"),
        (firmware, "AirQualityStation.bin"),
    ]
    if boot_app0:
        copies.insert(2, (boot_app0, "boot_app0.bin"))
    else:
        print("copy_release: WARNING boot_app0.bin not found")

    for src, name in copies:
        _copy_if_present(src, os.path.join(webflasher_dir, name), name)
        _copy_if_present(src, os.path.join(release_dir, name), name)

    ota_path = os.path.join(release_dir, "firmware.ota.bin")
    if os.path.exists(firmware):
        shutil.copy2(firmware, ota_path)
        md5 = _md5(ota_path)
        with open(ota_path + ".md5", "w", encoding="utf-8") as handle:
            handle.write(md5 + "\n")
        print("copy_release: -> firmware.ota.bin md5=%s" % md5)

    factory_path = os.path.join(release_dir, "firmware.factory.bin")
    if boot_app0 and all(os.path.exists(p) for p in (bootloader, partitions, firmware)):
        _merge_factory(env, bootloader, partitions, boot_app0, firmware, factory_path)

    manifest_path = _update_manifest(project_dir, version_tag)
    shutil.copy2(manifest_path, os.path.join(release_dir, "manifest.json"))
    _update_version_json(project_dir, version_tag, firmware)
    shutil.copy2(os.path.join(project_dir, "version.json"), os.path.join(release_dir, "version.json"))
    _update_index_version(project_dir, version_tag)
    print("copy_release: done -> webflasher/ and releases/%s/" % version)


env.AddPostAction("buildprog", copy_release_files)
