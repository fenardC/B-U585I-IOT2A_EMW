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

"""Shared helper for running external commands."""

import logging
import subprocess
from collections.abc import Callable, Sequence
from typing import Final

from colors import cyan, red


class SubprocessRunner:
    """Run external commands and report command failures."""

    def __init__(self,
                 logger: logging.Logger) -> None:
        """Initialize subprocess runner."""
        self._logger: Final[logging.Logger] = logger

    def start(self,
              command: Sequence[str],
              stdout: int | None = None,
              stderr: int | None = None) -> subprocess.Popen[bytes]:
        """Start a long-running command and return its process handle."""
        try:
            return subprocess.Popen(command, stdout=stdout, stderr=stderr)
        except OSError as error:
            self._logger.error("%s", red(f"Unable to start command: {error}"))
            raise RuntimeError("Unable to start subprocess.") from error

    def run(self,
            command: Sequence[str],
            failure_message: str,
            on_output: Callable[[str], None] | None = None) -> None:
        """Run a command, passing output through or processing it as it is produced."""
        self._logger.info("\n%s\n",
                          cyan(f"Processing command: {' '.join(command)}"))

        if on_output is None:
            with subprocess.Popen(command) as process:
                return_code = process.wait()
        else:
            with subprocess.Popen(command,
                                  stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT,
                                  text=True,
                                  encoding="utf-8",
                                  errors="replace") as process:
                assert process.stdout is not None
                process.stdout.reconfigure(newline="")

                for line in process.stdout:
                    self._logger.info("%s", line)
                    line = line.rstrip("\r\n")
                    if line:
                        on_output(line)

                return_code = process.wait()

        if return_code != 0:
            error = subprocess.CalledProcessError(return_code, command)
            self._logger.error("%s", red(f"Return code: {return_code}"))
            raise RuntimeError(red(failure_message)) from error
