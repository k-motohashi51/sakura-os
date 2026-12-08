"""Install a firmware image using sakura-ide's GR-SAKURA writer."""

import argparse
import fcntl
from pathlib import Path
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    args = parser.parse_args()
    # station では同じ checkout の IDE を使う。
    sibling = Path(__file__).resolve().parents[2] / "sakura-ide" / "src"
    if (sibling / "sakura_ide").is_dir():
        sys.path.insert(0, str(sibling))
    try:
        from sakura_ide.core.flash import flash_image
    except ModuleNotFoundError as error:
        if error.name != "sakura_ide":
            raise
        parser.exit(1, "flash: install sakura-ide or check it out alongside sakura-os.\n")

    try:
        with args.image.open("rb") as source:
            fcntl.flock(source, fcntl.LOCK_EX | fcntl.LOCK_NB)
            destination = flash_image(args.image)
        print(f"Copied firmware to {destination}.")
    except (OSError, ValueError) as error:
        parser.exit(1, f"flash: {error}\n")


if __name__ == "__main__":
    main()
