"""Compile actual firmware virtual policy on the host; no network or GPIO."""
import os
from pathlib import Path
import shutil
import subprocess
import pytest

def test_virtual_regression_host(tmp_path):
    compiler = shutil.which(os.environ.get('CXX', 'g++'))
    if compiler is None:
        pytest.skip('C++ compiler unavailable; native virtual regression NOT_RUN')
    here = Path(__file__).resolve().parent
    headers = here.parents[1] / 'tasmota' / 'tasmota_xdrv_driver'
    exe = tmp_path / 'virtual_regression.exe'
    subprocess.run([compiler, '-std=c++11', '-Wall', '-Wextra', '-Werror', '-I', str(headers), str(here/'virtual_regression_host.cpp'), '-o', str(exe)], check=True, timeout=60)
    result = subprocess.run([str(exe)], check=True, capture_output=True, text=True, timeout=10)
    assert result.stdout.count('PASS') == 3
