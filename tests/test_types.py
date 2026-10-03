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

"""Data types used by the firmware test runner."""

from dataclasses import dataclass


@dataclass(slots=True)
class TestCase:  # pylint: disable=too-many-instance-attributes
    """Test definition."""
    name: str
    send: str | None
    end_marker: str | None
    expects: list[str]
    firmware_applicable: list[str]
    read_symbol: str | None
    read_address: int | None
    expect_value: int | None


@dataclass(slots=True)
class TestResult:
    """Test execution result."""
    name: str
    passed: bool
    expected: str
    actual: str
    missing: str
