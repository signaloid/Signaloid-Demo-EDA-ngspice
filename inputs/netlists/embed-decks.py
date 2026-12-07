#!/usr/bin/env python3
"""
Authored 2026, Olle Hallqvist Elias.

Copyright (c) 2026, Signaloid.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
"""

"""
Embed the decks in this directory into src/main-sweep-decks.h.

The program compiles its decks in as string arrays and never reads these
files, so the binary has no runtime file dependency. The .spice files are the
source. Edit one, then run this script to regenerate the header.

With --check nothing is written. The script exits 1 if the header on disk
differs from what it would generate, which is how a stale header is caught.
"""

import argparse
import sys
from pathlib import Path

DECKS = {
    "adder.spice": "kSweepAdderDeck",
    "bandgap.spice": "kSweepBandgapDeck",
    "adder-ripple-carry-2.spice": "kSweepRippleCarry2Deck",
    "adder-ripple-carry-8.spice": "kSweepRippleCarry8Deck",
    "adder-ripple-carry-16.spice": "kSweepRippleCarry16Deck",
}

HEADER = """\
/*
 *	Authored 2026, Olle Hallqvist Elias.
 *
 *	Copyright (c) 2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

/*
 *	GENERATED FILE. Do not edit. Each array is one deck from inputs/netlists/,
 *	line for line. Edit the .spice file and run inputs/netlists/embed-decks.py.
 *	Included once, by kernel.c.
 */
"""


def c_string(line: str) -> str:
    """
    Quote one netlist line as a C string literal.

    Args:
        line: The netlist line, without its newline.

    Returns:
        The line as a C string literal.
    """
    return '"' + line.replace("\\", "\\\\").replace('"', '\\"') + '"'


def render(netlist_directory: Path) -> str:
    """
    Build the text of the header from the decks on disk.

    Args:
        netlist_directory: The directory holding the .spice files.

    Returns:
        The full header text.
    """
    parts = [HEADER]
    for file_name, array_name in DECKS.items():
        lines = (netlist_directory / file_name).read_text().splitlines()
        parts.append(f"\nstatic const char * const {array_name}[] =\n{{\n")
        parts.extend(f"\t{c_string(line)},\n" for line in lines)
        parts.append("\tNULL,\n};\n")

    return "".join(parts)


def main() -> int:
    """
    Regenerate the header, or with --check compare it against the decks.

    Returns:
        0 on success, 1 if --check finds the header stale.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check",
        action="store_true",
        help="compare instead of writing, exit 1 if the header is stale",
    )
    arguments = parser.parse_args()

    here = Path(__file__).resolve().parent
    header_path = here.parent.parent / "src" / "main-sweep-decks.h"
    generated = render(here)

    if not arguments.check:
        header_path.write_text(generated)
        print(f"wrote {header_path.name} from {len(DECKS)} decks")
        return 0

    if header_path.exists() and header_path.read_text() == generated:
        print(f"{header_path.name} matches all {len(DECKS)} decks")
        return 0

    print(f"{header_path.name} is stale, run inputs/netlists/embed-decks.py")
    return 1


if __name__ == "__main__":
    sys.exit(main())
