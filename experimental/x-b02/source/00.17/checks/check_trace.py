from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
source = Path(__file__).resolve().with_name("trace.cpp")
with TemporaryDirectory() as directory:
    binary = Path(directory) / "trace"
    subprocess.run(["clang++", "-O2", "-std=c++20", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], cwd=directory, check=True)
