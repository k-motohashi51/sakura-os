"""Install a sketch on one USB-connected GR-SAKURA from macOS."""

from contextlib import ExitStack
import fcntl
import os
from pathlib import Path
import plistlib
import subprocess
import sys
import termios
import time
import tty


RUNTIME = (0x045B, 0x0234)
LOADER = (0x2129, 0x0532)
VOLUME = Path("/Volumes/GR-SAKURA")
TIMEOUT = 15


def descendants(node):
    yield node
    for child in node.get("IORegistryEntryChildren", []):
        yield from descendants(child)


def connected_board():
    registry = subprocess.check_output(
        ["/usr/sbin/ioreg", "-a", "-l", "-r", "-c", "IOUSBHostDevice"]
    )
    boards = {}
    for root in plistlib.loads(registry):
        for node in descendants(root):
            ids = node.get("idVendor"), node.get("idProduct")
            if ids in (RUNTIME, LOADER) and node.get("IOObjectClass") == "IOUSBHostDevice":
                boards[node["locationID"]] = (ids, node)
    if len(boards) > 1:
        raise RuntimeError("Multiple GR-SAKURA boards found. Connect only the board you want to flash.")
    return next(iter(boards.values()), None)


def restore_port(fd, saved):
    try:
        termios.tcsetattr(fd, termios.TCSANOW, saved)
    except termios.error:
        pass  # 基板が再起動すると元のシリアルポートは切断される。


def request_reboot(node, resources):
    ports = {n["IOCalloutDevice"] for n in descendants(node) if "IOCalloutDevice" in n}
    if len(ports) != 1:
        return False  # macOSがまだシリアルポートを準備している。
    port = ports.pop()
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    resources.callback(os.close, fd)
    resources.callback(restore_port, fd, termios.tcgetattr(fd))
    tty.setraw(fd, termios.TCSANOW)
    command = b"REBOOT_FIRMWARE\n"
    if os.write(fd, command) != len(command):
        raise RuntimeError(f"Failed to send the reboot request on {port}.")
    print(f"Sent reboot request on {port}.", flush=True)
    return True


def is_loader_volume(node):
    if not os.path.ismount(VOLUME):
        return False
    result = subprocess.run(
        ["/usr/sbin/diskutil", "info", "-plist", str(VOLUME)], capture_output=True
    )
    if result.returncode:
        return False
    disk = plistlib.loads(result.stdout).get("DeviceIdentifier")
    return bool(disk) and any(n.get("BSD Name") == disk for n in descendants(node))


def flash(image):
    deadline = time.monotonic() + TIMEOUT
    requested = False
    location = None
    with ExitStack() as resources:
        while time.monotonic() < deadline:
            board = connected_board()
            if board:
                mode, node = board
                if location is None:
                    location = node["locationID"]
                if node["locationID"] != location:
                    raise RuntimeError("The board's USB port changed during flashing.")
                if mode == LOADER and is_loader_volume(node):
                    print(f"Copying {image.name} to {VOLUME}...", flush=True)
                    subprocess.run(["/bin/cp", "-X", str(image), "sketch.bin"],
                                   cwd=VOLUME, check=True)
                    return
                if mode == RUNTIME and not requested:
                    requested = request_reboot(node, resources)
            time.sleep(0.25)
        raise RuntimeError(
            f"Timed out after {TIMEOUT} seconds waiting for {VOLUME}. "
            "Press the red RESET button on the board. When the drive appears, run 'make flash' again."
        )


if __name__ == "__main__":
    try:
        image = Path(sys.argv[1]).resolve(strict=True)
        with image.open("rb") as source:
            fcntl.flock(source, fcntl.LOCK_EX | fcntl.LOCK_NB)
            flash(image)
        print("Copy complete.")
    except (OSError, RuntimeError, termios.error, subprocess.CalledProcessError) as error:
        sys.exit(f"flash: {error}")
