"""make_test_files.py - writes day files with known content for testing the reading.

Usage:
    python tools/make_test_files.py D:\\

Writes test files into the given folder (normally the USB stick) and prints
what the days screen of the board must show for each of them. All test days
are in January 2025, so they do not mix with the days the logger writes.
Existing files with the same names are overwritten; nothing else is touched.

The files cover: a complete day, a day with only some hours, broken lines of
every kind, a file with header only, an empty file, a file that ends exactly at
a sector boundary, and files that are not day files and must be ignored.
No third-party packages needed (Python 3.8+).
"""
import pathlib
import sys

HEADER = "sep=,\r\ntime,lux\r\n"
LUX_MAX = 0xFFFE


def line(minute, lux):
    return "%02d:%02d,%06d\r\n" % (minute // 60, minute % 60, lux)


def expected(samples):
    """What the days screen shows for a list of lux values (in file order)."""
    if not samples:
        return "Samples 0000"
    return "Samples %04d   Min %05d Max %05d   Avg %05d" % (
        len(samples), min(samples), max(samples), sum(samples) // len(samples))


def build():
    """Returns a list of (file name, text, expected line on the board or None)."""
    files = []

    values = [m * 40 for m in range(1440)]
    files.append(("20250101.CSV", HEADER + "".join(line(m, v) for m, v in enumerate(values)),
                  expected(values) + "   (a complete day)"))

    minutes = range(8 * 60, 18 * 60)
    files.append(("20250102.CSV", HEADER + "".join(line(m, 1000) for m in minutes),
                  expected([1000] * len(minutes)) + "   (08:00-17:59 only)"))

    text = (HEADER
            + "00:00,000010\r\n"
            + "00:01,000020\r\n"
            + "00:0\r\n"                    # cut off and repaired
            + "00:02,000030\n"              # LF only
            + "00:02,000031\r\n"            # the same minute again: reported twice
            + "12:30,070000\r\n"            # above 65534: read as 65534
            + "24:00,000001\r\n"            # impossible hour
            + "12:60,000001\r\n"            # impossible minute
            + "23:58,00012\r\n"             # 5 digits
            + "this line is much too long to be a sample line\r\n"
            + "\r\n"
            + "23:59,000099")               # no line break at the end
    files.append(("20250103.CSV", text,
                  expected([10, 20, 30, 31, LUX_MAX, 99]) + "   (broken lines are skipped)"))

    files.append(("20250104.CSV", HEADER, expected([]) + "   (header only)"))
    files.append(("20250105.CSV", "", None))                        # empty: not listed

    values = [m * 3 for m in range(256)]
    text = "".join(line(m, v) for m, v in enumerate(values))        # no header: 3584 bytes
    assert len(text) % 512 == 0
    files.append(("20250106.CSV", text,
                  expected(values) + "   (ends exactly at a sector boundary)"))

    # Not day files: the board must ignore them.
    files.append(("NOTES.CSV", "some notes\r\n", None))
    files.append(("2025010.CSV", "00:00,000001\r\n", None))         # 7 digits
    files.append(("20251340.CSV", "00:00,000001\r\n", None))        # month 13
    files.append(("20250107.TXT", "00:00,000001\r\n", None))        # other extension
    return files


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    folder = pathlib.Path(sys.argv[1])
    if not folder.is_dir():
        print("Folder not found: %s" % folder)
        return 1

    files = build()
    for name, text, _ in files:
        (folder / name).write_bytes(text.encode("ascii"))
    print("Wrote %d test files to %s" % (len(files), folder))
    print()
    print("The days screen of the board must list these test days (plus the days")
    print("the logger wrote itself), oldest first:")
    for name, _, shown in files:
        if shown is not None:
            print("  %s-%s-%s   %s" % (name[0:4], name[4:6], name[6:8], shown))
    print()
    print("These files must NOT appear as days:")
    print("  " + ", ".join(name for name, _, shown in files if shown is None))
    return 0


if __name__ == "__main__":
    sys.exit(main())
