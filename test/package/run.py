# Copyright (c) 2018 - 2023 Marcel Walter
# Copyright (c) 2023 - present Chair for Design Automation, Technical University of Munich
# All rights reserved.
#
# SPDX-License-Identifier: MIT
#
# Licensed under the MIT License

"""Build and run consumers of a relocated fiction installation."""

from __future__ import annotations

import argparse
import shutil
import subprocess
import tempfile
from pathlib import Path


def main() -> None:
    """Install fiction, remove its producer tree, and test the relocated package.

    Raises:
        FileNotFoundError: If CMake is unavailable.
        AssertionError: If missing required TinyXML2 does not produce the expected failure.
    """
    cmake = shutil.which("cmake")
    if cmake is None:
        msg = "CMake executable is unavailable"
        raise FileNotFoundError(msg)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cmake-option", action="append", default=[])
    args = parser.parse_args()
    source = Path(__file__).resolve().parents[2]
    scratch = source / ".ai"
    scratch.mkdir(exist_ok=True)

    def run(*command: str | Path) -> None:
        """Run a command and stop on failure.

        Args:
            command: Program and arguments.
        """
        subprocess.run(list(map(str, command)), check=True)

    with tempfile.TemporaryDirectory(prefix="package-", dir=scratch) as temporary:
        work = Path(temporary)
        producer_workspace = tempfile.TemporaryDirectory(prefix="producer-", dir=work)
        producer = Path(producer_workspace.name)
        producer_build = producer / "build"
        for directory in ("include", "cmake", "vendors"):
            shutil.copytree(source / directory, producer / directory)
        shutil.copy2(source / "CMakeLists.txt", producer / "CMakeLists.txt")
        shutil.copytree(source / "test/package", work / "consumer-source")
        prefix = work / "prefix"
        run(
            cmake,
            "-S",
            producer,
            "-B",
            producer_build,
            "-G",
            "Ninja",
            "-DFICTION_TEST=OFF",
            "-DFICTION_ENABLE_CACHE=OFF",
            "-DCMAKE_BUILD_TYPE=Release",
            f"-DCMAKE_INSTALL_PREFIX={prefix.as_posix()}",
            *args.cmake_option,
        )
        run(cmake, "--build", producer_build, "--parallel", "2")
        run(cmake, "--install", producer_build)
        relocated = work / "relocated"
        prefix.rename(relocated)
        # TemporaryDirectory handles Git's read-only pack files on Windows.
        producer_workspace.cleanup()

        # Default package locations must not override co-installed dependencies.
        shadow = work / "shadow"
        shadow.mkdir()
        (shadow / "mockturtleConfig.cmake").write_text(
            'message(FATAL_ERROR "Selected unrelated mockturtle")\n',
            encoding="utf-8",
        )
        (shadow / "tinyxml2-config.cmake").write_text(
            'message(FATAL_ERROR "Selected unrelated tinyxml2")\n',
            encoding="utf-8",
        )
        build = work / "consumer-build"
        run(
            cmake,
            "-S",
            work / "consumer-source",
            "-B",
            build,
            "-G",
            "Ninja",
            "-DCMAKE_BUILD_TYPE=Release",
            f"-Dfiction_DIR={relocated.as_posix()}/lib/cmake/fiction",
            f"-DCMAKE_PREFIX_PATH={shadow.as_posix()}",
            f"-Dmockturtle_DIR={shadow.as_posix()}",
            f"-Dtinyxml2_DIR={shadow.as_posix()}",
            "-Dtinyxml2_SHARED_LIBS=ON",
        )
        run(cmake, "--build", build, "--parallel", "2", "--verbose")
        run("ctest", "--test-dir", build, "--output-on-failure")
        if (relocated / "lib/cmake/fiction/FindZ3.cmake").is_file():
            run(
                cmake,
                "-S",
                work / "consumer-source",
                "-B",
                work / "missing-z3-build",
                "-G",
                "Ninja",
                "-DEXPECT_MISSING_DEPENDENCY=Z3",
                "-DCMAKE_DISABLE_FIND_PACKAGE_Z3=ON",
                f"-Dfiction_DIR={relocated.as_posix()}/lib/cmake/fiction",
            )
        config_only = work / "missing-mockturtle/lib/cmake/fiction"
        config_only.mkdir(parents=True)
        shutil.copy2(relocated / "lib/cmake/fiction/fictionConfig.cmake", config_only)
        run(
            cmake,
            "-S",
            work / "consumer-source",
            "-B",
            work / "missing-dependency-build",
            "-G",
            "Ninja",
            "-DEXPECT_MISSING_DEPENDENCY=mockturtle",
            f"-Dfiction_DIR={config_only.as_posix()}",
        )
        (relocated / "lib/cmake/tinyxml2").rename(work / "unavailable-tinyxml2")
        run(
            cmake,
            "-S",
            work / "consumer-source",
            "-B",
            work / "missing-tinyxml2-build",
            "-G",
            "Ninja",
            "-DEXPECT_MISSING_DEPENDENCY=tinyxml2",
            f"-Dfiction_DIR={relocated.as_posix()}/lib/cmake/fiction",
        )
        required = subprocess.run(
            [
                cmake,
                "-S",
                str(work / "consumer-source"),
                "-B",
                str(work / "required-tinyxml2-build"),
                "-G",
                "Ninja",
                f"-Dfiction_DIR={relocated.as_posix()}/lib/cmake/fiction",
            ],
            check=False,
            capture_output=True,
            text=True,
        )
        diagnostic = required.stdout + required.stderr
        if required.returncode == 0 or "tinyxml2-config.cmake" not in diagnostic:
            msg = f"Missing required TinyXML2 did not report failure:\n{diagnostic}"
            raise AssertionError(msg)


if __name__ == "__main__":
    main()
