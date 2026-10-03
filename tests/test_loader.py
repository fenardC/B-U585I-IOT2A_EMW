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

"""Load configured firmware test cases."""

import configparser

from test_types import TestCase


def load_test_case(config: configparser.ConfigParser,
                   section_name: str) -> TestCase:
    """Load a test case from test.ini."""
    section: configparser.SectionProxy = config[section_name]

    expects: list[str] = []

    key: str

    for key \
    in sorted((candidate for candidate in section.keys() if candidate.startswith("expect_")),
              key=lambda candidate: int(candidate.split("_", 1)[1])):
        expects.append(section[key])

    firmware_applicable: list[str] = []

    if "firmware_applicable" in section:
        firmware_applicable = [
            item.strip()
            for item in section["firmware_applicable"].split(",")
            if item.strip()
        ]

    read_address: int | None = None

    if "read_address" in section:
        read_address = int(section["read_address"], 0)

    expect_value: int | None = None

    if "expect_value" in section:
        expect_value = int(section["expect_value"], 0)

    return TestCase(name=section.get("name", section_name),
                    send=section.get("send"),
                    end_marker=section.get("end_marker"),
                    expects=expects,
                    firmware_applicable=firmware_applicable,
                    read_symbol=section.get("read_symbol"),
                    read_address=read_address,
                    expect_value=expect_value)
