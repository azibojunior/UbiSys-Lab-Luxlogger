"""check_csv.py - checks the lux logger day files on a USB stick (or any folder).

Usage:
    python tools/check_csv.py D:\\

For every file named YYYYMMDD.CSV it checks the format written by LuxCsv.c:
    sep=,
    time,lux
    HH:MM,NNNNNN      one line per minute, CR LF line endings
and reports the number of samples, the covered time span, missing minutes,
duplicates, lines out of order, broken lines and min/max/average lux.

Broken lines can happen when the stick is pulled out while the logger writes;
the logger then starts the next line on a new line, so only that one line is
lost. Exit code: 0 = all files readable, 1 = no day file found or a file has
problems that the logger should never produce (e.g. missing header).
No third-party packages needed (Python 3.8+).
"""
import datetime
import pathlib
import re
import sys

FILE_NAME = re.compile(r"^(\d{4})(\d{2})(\d{2})\.CSV$", re.IGNORECASE)
DATA_LINE = re.compile(r"^(\d{2}):(\d{2}),(\d{6})$")
HEADER = ["sep=,", "time,lux"]
LUX_MAX = 0xFFFE


def check_file(path):
    """Returns (summary lines, serious problem found)."""
    match = FILE_NAME.match(path.name)
    year, month, day = (int(x) for x in match.groups())
    report = []
    serious = False
    try:
        datetime.date(year, month, day)
    except ValueError:
        report.append("  file name is not a valid date")
        serious = True

    raw = path.read_bytes()
    text = raw.decode("ascii", errors="replace")
    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()                         # file ends with a line break
    else:
        report.append("  last line has no line break (file was cut off while writing)")
    lf_only = sum(1 for line in lines if not line.endswith("\r"))
    lines = [line.rstrip("\r") for line in lines]

    if lines[:2] != HEADER:
        report.append("  header missing or wrong: %r" % lines[:2])
        serious = True
    if lf_only:
        report.append("  %d line(s) end with LF instead of CR LF" % lf_only)

    minutes = {}
    order_errors = 0
    duplicates = 0
    saturated = 0
    broken = []
    last_minute = -1
    for number, line in enumerate(lines, start=1):
        if number <= 2 and line in HEADER:
            continue
        m = DATA_LINE.match(line)
        if not m or int(m.group(1)) > 23 or int(m.group(2)) > 59:
            broken.append((number, line))
            continue
        minute = int(m.group(1)) * 60 + int(m.group(2))
        value = int(m.group(3))
        if value > LUX_MAX:                 # the board reads such a value as LUX_MAX
            saturated += 1
            value = LUX_MAX
        if minute in minutes:
            duplicates += 1
        elif minute < last_minute:
            order_errors += 1
        minutes[minute] = value             # the last value of a minute wins
        last_minute = max(last_minute, minute)

    if minutes:
        first, last = min(minutes), max(minutes)
        missing = (last - first + 1) - len(minutes)
        values = list(minutes.values())
        report.insert(0, "  %4d samples  %02d:%02d-%02d:%02d  missing in between: %d  "
                         "lux min/avg/max: %d/%d/%d"
                      % (len(minutes), first // 60, first % 60, last // 60, last % 60,
                         missing, min(values), sum(values) // len(values), max(values)))
    else:
        report.insert(0, "  no samples")
    if duplicates:
        report.append("  %d minute(s) appear more than once (e.g. after a reset)" % duplicates)
    if saturated:
        report.append("  %d value(s) above %d, read as %d" % (saturated, LUX_MAX, LUX_MAX))
    if order_errors:
        report.append("  %d line(s) out of time order (clock was set back?)" % order_errors)
    if broken:
        report.append("  %d broken line(s), e.g. line %d: %r" % (len(broken), broken[0][0], broken[0][1]))
    return report, serious


def main():
    folder = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".")
    files = sorted(p for p in folder.iterdir() if p.is_file() and FILE_NAME.match(p.name))
    if not files:
        print("No day files (YYYYMMDD.CSV) found in %s" % folder)
        return 1
    any_serious = False
    for path in files:
        report, serious = check_file(path)
        any_serious |= serious
        print("%s  %s" % (path.name, "PROBLEM" if serious else "OK"))
        print("\n".join(report))
    if (folder / "TEST.TXT").exists():
        print("Note: TEST.TXT is a leftover of the first USB test and can be deleted.")
    return 1 if any_serious else 0


if __name__ == "__main__":
    sys.exit(main())
