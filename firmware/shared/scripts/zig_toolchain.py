"""Build the PC tests with the Zig compiler pinned in uv.lock, on every system.

PlatformIO's native platform always runs programs called gcc, g++, ar and ranlib, and
resets CC and CXX after this script. So wrappers with those names go first on the PATH
that this build uses. Nothing outside the build directory changes.
"""

import os
import sys
from pathlib import Path

Import("env")  # noqa: F821

WRAPPERS = {"gcc": "cc", "g++": "c++", "ar": "ar", "ranlib": "ranlib"}

wrapper_dir = Path(env.subst("$PROJECT_BUILD_DIR")) / "zig-wrappers"  # noqa: F821
wrapper_dir.mkdir(parents=True, exist_ok=True)
for name, zig_command in WRAPPERS.items():
    if os.name == "nt":
        script = f'@"{sys.executable}" -m ziglang {zig_command} %*\r\n'
        path = wrapper_dir / f"{name}.bat"
    else:
        script = f'#!/bin/sh\nexec "{sys.executable}" -m ziglang {zig_command} "$@"\n'
        path = wrapper_dir / name
    if not path.exists() or path.read_bytes() != script.encode():
        path.write_bytes(script.encode())
        path.chmod(0o755)

env.PrependENVPath("PATH", str(wrapper_dir))  # noqa: F821
