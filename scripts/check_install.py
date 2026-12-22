"""Install/relocate/consume/package/remove only fresh owned temporary fixtures."""
from pathlib import Path
import argparse
import os
import stat
import subprocess
import sys
import tempfile
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("build", type=Path)
parser.add_argument("--config", choices=["Debug", "Release"], required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parent.parent
build = args.build.resolve()


def run(command, **kwargs):
    result = subprocess.run([str(item) for item in command], text=True,
                            capture_output=True, timeout=180, **kwargs)
    if result.returncode:
        raise RuntimeError(f"Command failed: {command}\n{result.stdout}\n{result.stderr}")
    return result.stdout


def within(path, parent):
    return path.resolve().is_relative_to(parent.resolve()) and path.resolve() != parent.resolve()


with tempfile.TemporaryDirectory(prefix="rewinddb-install-") as temporary:
    owned = Path(temporary).resolve()
    stage = owned / "original prefix with spaces"
    sentinel = owned / "unrelated.txt"
    sentinel.write_text("preserve", encoding="utf-8")
    run(["cmake", "--install", build, "--config", args.config, "--prefix", stage])
    cli_name = "rewinddb_cli.exe" if os.name == "nt" else "rewinddb_cli"
    if not (stage / "bin" / cli_name).is_file():
        raise SystemExit("Install did not supply the public CLI")
    manifest = (build / "install_manifest.txt").read_text(encoding="utf-8").splitlines()
    files = [Path(item) for item in manifest]
    if not files or any(not within(item, stage) or item.is_symlink() for item in files):
        raise SystemExit("Install manifest escaped the owned prefix or used symlinks")
    relative = [item.relative_to(stage) for item in files]
    version = stage / "share/rewinddb/VERSION"
    if version.read_text(encoding="utf-8").strip() != "0.1.0-rc.1":
        raise SystemExit("Candidate version metadata differs")

    relocated = owned / "relocated prefix with spaces"
    stage.rename(relocated)
    cache = (build / "CMakeCache.txt").read_text(encoding="utf-8")
    generator = next(line.split("=", 1)[1] for line in cache.splitlines()
                     if line.startswith("CMAKE_GENERATOR:INTERNAL="))
    consumer = owned / "consumer build"
    run(["cmake", "-S", root / "tests/installed", "-B", consumer, "-G", generator,
         f"-DCMAKE_BUILD_TYPE={args.config}", f"-DCMAKE_PREFIX_PATH={relocated}",
         "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF", "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF"])
    run(["cmake", "--build", consumer, "--config", args.config, "--parallel", "1"])
    executables = list(consumer.rglob("rewinddb_consumer.exe" if cli_name.endswith(".exe") else "rewinddb_consumer"))
    if len(executables) != 1:
        raise SystemExit("Installed consumer executable missing or ambiguous")
    run([executables[0], owned / "consumer.wal"])
    run([sys.executable, root / "scripts/verify_portfolio.py", relocated / "bin" / cli_name])

    packages = owned / "packages"
    run(["cpack", "--config", build / "CPackConfig.cmake", "-C", args.config,
         "-G", "ZIP", "-B", packages])
    archives = list(packages.glob("*.zip"))
    if len(archives) != 1:
        raise SystemExit("Expected exactly one local ZIP candidate")
    extracted = owned / "extracted package"
    with zipfile.ZipFile(archives[0]) as archive:
        if any(not within(extracted / item.filename, extracted) for item in archive.infolist()):
            raise SystemExit("Package member escaped extraction prefix")
        cli_modes = [item.external_attr >> 16 for item in archive.infolist()
                     if Path(item.filename).name == cli_name]
        if os.name != "nt" and (len(cli_modes) != 1 or not cli_modes[0] & stat.S_IXUSR):
            raise SystemExit("Packaged CLI lacks Unix executable permission metadata")
        archive.extractall(extracted)
    packaged = list(extracted.rglob(cli_name))
    if len(packaged) != 1:
        raise SystemExit("Packaged CLI missing or ambiguous")
    if not cli_name.endswith(".exe"):
        # Python's ZIP extraction does not restore archived Unix permissions.
        packaged[0].chmod(stat.S_IMODE(cli_modes[0]))
    run([sys.executable, root / "scripts/verify_portfolio.py", packaged[0]])
    package_root = packaged[0].parent.parent
    if any(not (package_root / item).is_file() for item in relative):
        raise SystemExit("Package omitted installed public files")
    package_consumer = owned / "package consumer build"
    run(["cmake", "-S", root / "tests/installed", "-B", package_consumer, "-G", generator,
         f"-DCMAKE_BUILD_TYPE={args.config}", f"-DCMAKE_PREFIX_PATH={package_root}",
         "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF", "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF"])
    run(["cmake", "--build", package_consumer, "--config", args.config, "--parallel", "1"])
    package_executables = list(package_consumer.rglob("rewinddb_consumer.exe" if os.name == "nt" else "rewinddb_consumer"))
    if len(package_executables) != 1:
        raise SystemExit("Packaged public consumer missing or ambiguous")
    run([package_executables[0], owned / "package consumer.wal"])

    # Validate the complete removal set before mutating anything. Temp dirs only.
    removal = [relocated / item for item in relative]
    if any(not within(item, relocated) or item.is_symlink() or not item.is_file() for item in removal):
        raise SystemExit("Removal refused: invalid complete manifest")
    for item in removal:
        item.unlink()
    for item in sorted(relocated.rglob("*"), key=lambda path: len(path.parts), reverse=True):
        if item.is_dir():
            item.rmdir()
    if list(relocated.iterdir()) or sentinel.read_text(encoding="utf-8") != "preserve":
        raise SystemExit("Removal left files or changed unrelated sentinel")
    relocated.rmdir()
if owned.exists():
    raise SystemExit("Owned temporary install fixture cleanup failed")
print("PASS installed consumer, relocation, packaged CLI and confined manifest removal")
