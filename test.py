from pathlib import Path
import subprocess
import pytest

# Directory where this script is (project root)
ROOT = Path(__file__).resolve().parent
COMPILER = ROOT / "ifj26"

# All test files: tests/expect_N/*.scala, N is the expected exit code
TESTS = sorted((ROOT / "tests").glob("expect_*/*.scala"))


# pytest calls this function once for every file from TESTS,
# so no loop is needed - test_file is one file per call
@pytest.mark.parametrize("test_file", TESTS, ids=lambda p: str(p.relative_to(ROOT / "tests")))
def test_exit_code(test_file):

    # Expected exit code from directory name: "expect_1" -> 1
    expected = int(test_file.parent.name.split("_")[1])

    # Give the file to the compiler as stdin, like ./ifj26 < file
    with open(test_file) as source:
        result = subprocess.run([str(COMPILER)], stdin=source,
                                capture_output=True, text=True, timeout=5)

    assert result.returncode == expected, \
        f"expected {expected}, got {result.returncode}\n{result.stderr}"
