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

"""Utility for flash image of the STM32 board."""

import logging
import re
from pathlib import Path
from typing import Final

from colors import cyan, red
from subprocess_runner import SubprocessRunner


class FlashTool:
    """STM32 flash helper."""

    def __init__(self,
                 programmer: Path,
                 serial_number: str,
                 map_file: Path,
                 logger: logging.Logger) -> None:
        """Initialize flash tool."""
        self._programmer: Final[Path] = programmer
        self._serial_number: Final[str] = serial_number
        self._map_file: Final[Path] = map_file
        self.logger: logging.Logger = logger
        self._subprocess_runner: Final[SubprocessRunner] = SubprocessRunner(logger)

    def flash(self,
              firmware: Path | str,
              address: str | None = None) -> None:
        """Flash firmware to the target device."""
        firmware_path = firmware.as_posix() if isinstance(firmware, Path) else firmware
        is_binary: bool = Path(firmware_path).suffix.lower() == ".bin"

        command: list[str] = [self._programmer.as_posix()]
        command.extend(["-c", "port=SWD", f"sn={self._serial_number}"])

        if is_binary and address is not None:
            command.extend(["-d", firmware_path, address])
        else:
            command.extend(["-d", firmware_path])

        command.extend(["-v", "-rst"])

        target = f"{firmware_path} @ {address}" \
        if is_binary and address is not None else firmware_path

        self.logger.info("\n%s\n",
                         cyan(f"Flashing {target}"))

        self._subprocess_runner.run(command, "Unable to flash firmware.")

    def get_symbol_address(self,
                           symbol: str) -> int:
        """Get symbol address from map file."""
        pattern: re.Pattern[str] = \
        re.compile(rf"^(0x[0-9a-fA-F]+)\s+{re.escape(symbol)}$")

        with self._map_file.open(encoding="utf-8",
                                 errors="ignore") as file:
            for line in file:
                match = pattern.search(line.strip())

                if match is not None:
                    return int(match.group(1), 16)

        raise ValueError(red(f"{symbol} not found in {self._map_file}"))

    def read_u32(self,
                 address: int) -> int:
        """Read one 32-bit value from target memory."""
        command: list[str] = [self._programmer.as_posix()]
        command.extend(["-c", "port=SWD", f"sn={self._serial_number}"])
        command.extend(["-r32", hex(address), "1"])

        line_pattern: re.Pattern[str] = \
        re.compile(r"^\s*(0x[0-9a-fA-F]+)\s*:\s*(?:0x)?([0-9a-fA-F]{1,8})\s*$")
        value: int | None = None

        def parse_output_line(line: str) -> None:
            """Extract a matching memory value from one output line."""
            nonlocal value
            match = line_pattern.match(line)
            if match is not None and int(match.group(1), 16) == address:
                value = int(match.group(2), 16)

        self._subprocess_runner.run(command,
                                    "Unable to read target memory.",
                                    on_output=parse_output_line)

        if value is not None:
            return value

        raise RuntimeError(red(f"Unable to parse 32-bit memory read at {hex(address)}."))

    def read_variable_u32(self,
                          symbol: str) -> int:
        """Read one 32-bit value from target memory using symbol name."""
        return self.read_u32(self.get_symbol_address(symbol))
