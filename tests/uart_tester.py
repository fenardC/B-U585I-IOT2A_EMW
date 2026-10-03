#!/usr/bin/env python3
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

"""Tester using UART to send console commands and verify responses."""

from __future__ import annotations

import configparser
import logging
import os
import platform
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Final, Literal

from colorama import just_fix_windows_console
from serial import Serial, SerialException
from serial.tools import list_ports

from colors import cyan, green, red, yellow
from flash_tool import FlashTool
from subprocess_runner import SubprocessRunner
from test_loader import load_test_case
from test_runner import run_test
from test_types import TestCase, TestResult

_TESTS_DIRECTORY: Final[Path] = Path(__file__).resolve().parent
_RUNNING_PLATFORM: Final[str] = platform.system()
_PLATFORM_NAME = Literal["cygwin", "windows", "linux"]
_MAIN_APP_ERROR_SYMBOL: Final[str] = "MainAppError"
_MAIN_APP_ERROR_OK: Final[int] = 2

just_fix_windows_console()


def _platform_prefix(platform_name: str) -> _PLATFORM_NAME:
    """Return the configuration prefix for the current platform."""
    if platform_name.startswith("Windows"):
        return "windows"

    if platform_name.startswith("CYGWIN_NT"):
        return "cygwin"

    return "linux"


def _cube_bundle_root(platform_name: _PLATFORM_NAME) -> Path:
    """Return the configured STM32Cube bundle repository."""
    bundle_path = os.environ.get("CUBE_BUNDLE_PATH")
    if bundle_path:
        return Path(bundle_path)

    if platform_name in ("cygwin", "windows"):
        local_app_data = os.environ.get("LOCALAPPDATA")
        if not local_app_data:
            raise RuntimeError("LOCALAPPDATA must be set to locate STM32Cube bundles.")

        return Path(local_app_data) / "stm32cube" / "bundles"

    data_home = os.environ.get("XDG_DATA_HOME")
    if not data_home:
        data_home = str(Path.home() / ".local" / "share")

    return Path(data_home) / "stm32cube" / "bundles"


@dataclass(frozen=True, slots=True)
class PlatformConfig:
    """Board settings that vary by operating system."""

    programmer: Path
    uart_port: str
    echo_server: Path | None


@dataclass(frozen=True, slots=True)
class BoardConfig:
    """Typed board settings loaded from board.ini."""

    platform_name: _PLATFORM_NAME
    platform: PlatformConfig
    log_level: str
    stlink_serial_number: str
    flash_enabled: bool
    baudrate: int
    timeout_s: float

    @classmethod
    def from_file(cls,
                  filename: str | Path,
                  platform_name: _PLATFORM_NAME) -> BoardConfig:
        """Load board settings from an INI file."""
        board_parser = configparser.ConfigParser()
        with Path(filename).open(encoding="utf-8") as file:
            board_parser.read_file(file)

        echo_server_enabled = board_parser["ECHO_SERVER"].getboolean("enabled", fallback=False)
        echo_server_path = (Path(board_parser["ECHO_SERVER"][f"{platform_name}_path"])
            if echo_server_enabled
            else None
        )
        programmer_value = board_parser["TOOLS"][f"{platform_name}_programmer"]
        programmer_value = programmer_value.replace("$CUBE_BUNDLE_PATH",
                                                    str(_cube_bundle_root(platform_name)))
        programmer_path = Path(programmer_value)
        if not programmer_path.is_file():
            raise FileNotFoundError(
                f"STM32CubeProgrammer bundle executable not found: {programmer_path}"
            )

        uart_port = board_parser["UART"][f"{platform_name}_port"]
        platform_config = PlatformConfig(programmer=programmer_path,
                                         uart_port=uart_port,
                                         echo_server=echo_server_path)

        return cls(platform_name=platform_name,
                   platform=platform_config,
                   log_level=board_parser["LOG"].get("level", "INFO"),
                   stlink_serial_number=board_parser["STLINK"]["serial_number"],
                   flash_enabled=board_parser["FLASH"].getboolean("enabled", fallback=True),
                   baudrate=board_parser["UART"].getint("baudrate"),
                   timeout_s=board_parser["UART"].getfloat("timeout"))


class UartTestApplication:  # pylint: disable=too-few-public-methods
    """Run configured firmware tests on a board."""

    def __init__(self,
                 board_config: BoardConfig,
                 test_config: configparser.ConfigParser) -> None:
        """Initialize the application and its runtime dependencies."""
        self._board_config: Final[BoardConfig] = board_config
        self._test_config: Final[configparser.ConfigParser] = test_config
        self._platform_name: Final[_PLATFORM_NAME] = board_config.platform_name
        self._platform_config: Final[PlatformConfig] = board_config.platform
        self._logger: Final[logging.Logger] = logging.getLogger(__name__)
        self._subprocess_runner: Final[SubprocessRunner] = SubprocessRunner(self._logger)
        self._echo_server_proc: subprocess.Popen[bytes] | None = None

    @staticmethod
    def _should_run_test(test: TestCase,
                         firmware_name: str) -> bool:
        """Check whether test applies."""
        if not test.firmware_applicable:
            return True

        return firmware_name in test.firmware_applicable

    @staticmethod
    def _print_result(result: TestResult) -> None:
        """Print a test result and any unmet expectations."""
        print("\n=============================================")
        print(result.name)
        print("=============================================\n")
        print(result.actual)

        if result.passed:
            print(green("PASS"))
            return

        print(red("FAIL"))
        missing_items = [item.strip() for item in result.missing.split(",") if item.strip()]
        for item in missing_items:
            print(red(f"Missing: {item}"))

    def _start_echo_server(self) -> subprocess.Popen[bytes] | None:
        """Start the echo server executable when enabled."""
        echo_server_path = self._platform_config.echo_server
        if echo_server_path is None:
            return None

        echo_command: list[str] = [echo_server_path.as_posix(),
                                   "/p", "tcp", "/s", "7"]
        self._logger.info("%s", cyan(f"Starting echo server: {echo_command}"))
        return self._subprocess_runner.start(echo_command,
                                             stdout=subprocess.DEVNULL,
                                             stderr=subprocess.DEVNULL)

    def _firmware_cli_path(self,
                           firmware_file: Path) -> str:
        """Return the firmware path in the format expected by the flash CLI."""
        if self._platform_name != "cygwin":
            return firmware_file.as_posix()

        output: list[str] = []
        self._subprocess_runner.run(["cygpath", "-w", firmware_file.as_posix()],
                                    "Unable to convert firmware path.",
                                    on_output=output.append)
        windows_path = "".join(output).strip()
        if not windows_path:
            raise RuntimeError(f"cygpath returned an empty path for {firmware_file}")

        return windows_path

    def _flash_firmware(self,
                        firmware_file: Path,
                        flash_address: str,
                        flash_tool: FlashTool) -> None:
        """Flash firmware when enabled in the board configuration."""
        if not self._board_config.flash_enabled:
            self._logger.info(yellow("Flashing disabled"))
            return

        if not firmware_file.is_file():
            raise FileNotFoundError(red(f"Firmware not found: {firmware_file}"))

        firmware_cli_file = self._firmware_cli_path(firmware_file)
        self._logger.info(cyan(f"Flashing {firmware_cli_file}"))

        try:
            flash_tool.flash(firmware=firmware_cli_file,
                             address=flash_address)
        except RuntimeError as error:
            self._logger.error(red(f"Failed to flash {firmware_cli_file}: {error}"))
            raise

    def _run_firmware_tests(self,
                            uart: Serial,
                            firmware_name: str,
                            flash_tool: FlashTool) -> tuple[int, int]:
        """Run all applicable configured tests for a firmware."""
        total: int = 0
        passed: int = 0

        for section_name in self._test_config.sections():
            if not section_name.startswith("TEST_"):
                continue

            test_case: TestCase = load_test_case(self._test_config, section_name)
            if not self._should_run_test(test_case, firmware_name):
                self._logger.info(yellow(f"Skipping {test_case.name}"))
                continue

            result: TestResult = run_test(uart=uart,
                                          test=test_case,
                                          flash_tool=flash_tool,
                                          timeout_s=self._board_config.timeout_s)
            self._print_result(result)
            total += 1
            if result.passed:
                passed += 1

        return total, passed

    def _run_firmware(self,
                      firmware_name: str) -> tuple[int, int]:
        """Run all tests for one configured firmware."""
        firmware_section = self._test_config[firmware_name]
        firmware_binary: Path = (_TESTS_DIRECTORY / firmware_section["binary"]).resolve()
        flash_address: str = firmware_section.get("flash_address", "0x08000000")
        firmware_map: Path = (_TESTS_DIRECTORY / firmware_section["map_file"]).resolve()
        flash_tool = FlashTool(programmer=self._platform_config.programmer.resolve(),
                               serial_number=self._board_config.stlink_serial_number,
                               map_file=firmware_map,
                               logger=self._logger)
        main_app_error_address: int = flash_tool.get_symbol_address(_MAIN_APP_ERROR_SYMBOL)

        self._flash_firmware(firmware_binary, flash_address, flash_tool)
        self._logger.info("%s",
                          cyan(f"Opening {self._platform_config.uart_port} "
                               f"at {self._board_config.baudrate} baud"))

        with Serial(port=self._platform_config.uart_port,
                    baudrate=self._board_config.baudrate,
                    timeout=0.5) as uart:
            total, passed = self._run_firmware_tests(uart, firmware_name, flash_tool)

        main_app_error: int = flash_tool.read_u32(main_app_error_address)
        self._logger.info("%s\n",
                          cyan(f"MainAppError at 0x{main_app_error_address:08X}: "
                               f"{main_app_error} (expected {_MAIN_APP_ERROR_OK})"))

        main_app_error_passed: bool = main_app_error == _MAIN_APP_ERROR_OK
        main_app_error_missing: str = ("" if main_app_error_passed
                                       else f"MainAppError == {_MAIN_APP_ERROR_OK}")
        main_app_error_result: TestResult = \
            TestResult(name="Main application status",
                       passed=main_app_error_passed,
                       expected=f"MainAppError == {_MAIN_APP_ERROR_OK}",
                       actual=str(main_app_error),
                       missing=main_app_error_missing)

        self._print_result(main_app_error_result)
        total += 1
        if main_app_error_result.passed:
            passed += 1

        return total, passed

    def run(self) -> None:
        """Run configured firmware tests and print the summary."""
        self._logger.debug(cyan(self._platform_name))
        total: int = 0
        passed: int = 0

        try:
            self._echo_server_proc = self._start_echo_server()

            for firmware_name in self._test_config.sections():
                if not firmware_name.startswith("FIRMWARE_"):
                    continue

                firmware_total, firmware_passed = self._run_firmware(firmware_name)
                total += firmware_total
                passed += firmware_passed

        except SerialException as error:
            available_ports = ", ".join(port.device for port in list_ports.comports())
            if not available_ports:
                available_ports = "none detected"

            self._logger.error("%s\n%s\n%s\n",
                               red(f"UART error on {self._platform_config.uart_port}: {error}."),
                               red(f"Check that the board is connected, update the "
                                   f"{self._platform_name}_port in board.ini"),
                               red(f"if needed. Available serial ports: {available_ports}"))
            raise SystemExit(1) from None

        finally:
            if self._echo_server_proc is not None:
                self._logger.info("%s\n", cyan("Terminating echo server"))
                self._echo_server_proc.terminate()

                try:
                    self._echo_server_proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    self._echo_server_proc.kill()

        print("\n=============================================")
        print("SUMMARY")
        print("=============================================\n")
        print(green(f"Passed : {passed}"))
        print(red(f"Failed : {total - passed}"))
        print(green(f"Total  : {total}"))

        raise SystemExit(0 if passed == total else 1)


def main() -> None:
    """Main entry point for the firmware test runner."""
    platform_name = _platform_prefix(_RUNNING_PLATFORM)
    board_config = BoardConfig.from_file(_TESTS_DIRECTORY / "board.ini", platform_name)
    logging_level = getattr(logging, board_config.log_level.upper())
    logging.basicConfig(level=logging_level,
                        format="%(asctime)s %(levelname)-8s %(message)s")

    test_config = configparser.ConfigParser()
    with (_TESTS_DIRECTORY / "test.ini").open(encoding="utf-8") as file:
        test_config.read_file(file)

    UartTestApplication(board_config, test_config).run()


if __name__ == "__main__":
    main()
