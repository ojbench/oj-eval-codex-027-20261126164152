"""Compare a built interpreter with the published course tests and reference."""
import argparse
from pathlib import Path
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("executable", type=Path)
parser.add_argument("course_repository", type=Path)
args = parser.parse_args()


def run(executable, data):
    return subprocess.run(
        [str(executable.resolve())], input=data, capture_output=True,
        check=True, timeout=5,
    ).stdout


failures = []
cases = sorted((args.course_repository / "test").glob("trace*.txt"))
cases += sorted((args.course_repository / "test/scoped").glob("*.in"))
assert cases, "No course tests found"
for case in cases:
    data = case.read_bytes()
    expected = (
        run(args.course_repository / "Basic-Demo-64bit", data)
        if case.suffix == ".txt" else case.with_suffix(".out").read_bytes()
    )
    actual = run(args.executable, data)
    # Published scoped outputs sometimes omit their final newline.
    if actual.rstrip(b"\n") != expected.rstrip(b"\n"):
        failures.append(case.name)
        print(case.name, "expected:", repr(expected), "actual:", repr(actual))
print(f"Passed {len(cases) - len(failures)}/{len(cases)} tests")
raise SystemExit(bool(failures))
