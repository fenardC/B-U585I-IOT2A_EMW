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

"""Color methods for strings."""


def cyan(text: str) -> str:
    """Format text in cyan."""
    return f"\033[96m{text}\033[0m"

def green(text: str) -> str:
    """Format text in green."""
    return f"\033[92m{text}\033[0m"


def red(text: str) -> str:
    """Format text in red."""
    return f"\033[91m{text}\033[0m"


def yellow(text: str) -> str:
    """Format text in yellow."""
    return f"\033[93m{text}\033[0m"
