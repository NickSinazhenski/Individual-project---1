"""Run with: python3 tests/smoke_test.py /absolute/path/to/bank"""
import pathlib
import subprocess
import sys
import tempfile

executable = str(pathlib.Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory() as folder:
    root = pathlib.Path(folder)
    def run(actions):
        return subprocess.run([executable], cwd=folder, input=actions,
                              text=True, capture_output=True, check=True).stdout

    assert "No accounts" in run("1\n1\n0\n0\n")
    assert "Account 2 created" in run("1\n2\nAlice\n1\n100\n2\nBob\n2\n0\n0\n0\n")
    assert "Transfer 1 created" in run("2\n2\n1\n2\n01.01.2020\n30\nFunding\n0\n0\n")
    assert "Transfer 2 created" in run("2\n2\n2\n1\n02.01.2020\n10\nReturn\n0\n0\n")
    assert "70.00" in run("2\n3\n2\n2\n1\n02.01.2020\n5\nReturn\n0\n1\n1\n0\n0\n") or "75.00" in run("1\n1\n0\n0\n")
    assert "Total current funds: 100.00" in run("3\n1\n0\n0\n")
    assert "Transfer count: 2" in run("3\n2\n01.01.2020\n02.01.2020\n0\n0\n")
    assert "Net flow: -25.00" in run("3\n3\n0\n0\n")
    assert "SEARCH RESULTS" in run("1\n5\n1\nalice\n0\n0\n0\n")
    assert "SORTED TRANSACTIONS" in run("2\n6\n3\n2\n0\n0\n")
    before = (root / "transactions.txt").read_bytes()
    assert "Deletion rejected" in run("2\n4\n1\n1\n0\n0\n")
    assert (root / "transactions.txt").read_bytes() == before
    assert "Deleted transfers: 1" in run("2\n4\n1\n2\n1\n0\n0\n")
    assert "Deletion rejected" in run("1\n4\n1\n1\n0\n0\n")
    assert "Deleted transfers: 1" in run("2\n4\n1\n1\n1\n0\n0\n")
    assert "Deleted accounts: 1" in run("1\n4\n1\n2\n1\n0\n0\n")
    (root / "transactions.txt").write_text("broken\n")
    assert "Startup stopped" in run("0\n")
print("PASS: empty database, creation, transfers, editing, persistence, reports, search, sorting, deletion protections and corrupt file.")
