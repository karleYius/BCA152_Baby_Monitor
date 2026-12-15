from pathlib import Path
import argparse
import subprocess
from tempfile import TemporaryDirectory

parser = argparse.ArgumentParser()
parser.add_argument("--test", action="store_true", help="Run host regression tests")
parser.parse_args()
root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    exe = Path(tmp)/"events.exe"
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-Imain",
                    "tests/host.cpp", "-o", str(exe)], check=True, cwd=root)
    subprocess.run([str(exe)], check=True)
