
# Copyright (C) 2025-2026 C.Fenard.
# SPDX-License-Identifier: GPL-3.0-or-later
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <http://www.gnu.org/licenses/>.

"""Execute configured UART and memory-read tests."""

import time
from collections import Counter

from serial import Serial

from flash_tool import FlashTool
from test_types import (
    TestCase,
    TestResult,
)


def _run_memory_read_test(test: TestCase,
                          flash_tool: FlashTool) -> TestResult:
    """Run a test that reads a value from firmware memory."""
    if test.read_symbol is not None and test.read_address is not None:
        raise ValueError("A memory-read test cannot specify both read_symbol and read_address.")

    if test.read_symbol is not None:
        address = flash_tool.get_symbol_address(test.read_symbol)
    else:
        assert test.read_address is not None
        address = test.read_address

    value = flash_tool.read_u32(address)
    if test.expect_value is None:
        condition = "expect_value configured for memory-read test"
        return TestResult(name=test.name,
                          passed=False,
                          expected=condition,
                          actual=str(value),
                          missing=condition)

    condition = f"value == {test.expect_value}"
    missing = "" if value == test.expect_value else condition
    return TestResult(name=test.name,
                      passed=not missing,
                      expected=condition,
                      actual=str(value),
                      missing=missing)


def run_test(uart: Serial,
             test: TestCase,
             flash_tool: FlashTool,
             timeout_s: float) -> TestResult:
    """Run a configured test and report unmet expectations."""

    if test.read_symbol is not None or test.read_address is not None:
        return _run_memory_read_test(test, flash_tool)

    uart.reset_input_buffer()

    if test.send:
        uart.write(f"{test.send}\r\n".encode())
        uart.flush()

    response: str = ""
    start_time: float = time.monotonic()
    end_marker_found = test.end_marker is None

    while time.monotonic() - start_time < timeout_s:
        line: str = uart.readline().decode(errors="replace").strip()

        if line:
            response += (line + "\n")

        if test.end_marker is not None and test.end_marker in response:
            end_marker_found = True
            break

    expected = list(test.expects)
    missing: list[str] = []

    for text, count in Counter(test.expects).items():
        missing.extend([text] * max(0, count - response.count(text)))

    if test.end_marker is not None:
        marker_condition = f"end marker: {test.end_marker}"
        expected.append(marker_condition)
        if not end_marker_found:
            missing.append(marker_condition)

    return TestResult(name=test.name,
                      passed=not missing,
                      expected=", ".join(expected),
                      actual=response,
                      missing=", ".join(missing))
