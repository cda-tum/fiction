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
        AssertionError: If a license file is missing or CMake misses a dependency error.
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
        # Reuse the populated sources for a configure-only add_subdirectory check.
        run(
            cmake,
            "-S",
            work / "consumer-source/embedded",
            "-B",
            producer / "embedded",
            "-G",
            "Ninja",
            f"-DFETCHCONTENT_BASE_DIR={producer_build.as_posix()}/_deps",
            *args.cmake_option,
            f"-DFICTION_SOURCE_DIR={producer.as_posix()}",
            "-DCMAKE_BUILD_TYPE=",
            "-DFETCHCONTENT_FULLY_DISCONNECTED=ON",
        )
        relocated = work / "relocated"
        prefix.rename(relocated)
        for license_file in ("gpl2.txt", "gpl3.txt"):
            if not (relocated / "share/licenses/fiction/alglib" / license_file).is_file():
                msg = f"Missing installed ALGLIB license file {license_file}"
                raise AssertionError(msg)
        # TemporaryDirectory handles Git's read-only pack files on Windows.
        producer_workspace.cleanup()

        # Default package locations must not override co-installed dependencies.
        shadow = work / "shadow"
        shadow.mkdir()
        configs = {
            "mockturtle": "mockturtleConfig.cmake",
            "tinyxml2": "tinyxml2-config.cmake",
            "ALGLIB": "alglib-config.cmake",
        }
        for dependency, config in configs.items():
            (shadow / config).write_text(
                f'message(FATAL_ERROR "Selected unrelated {dependency}")\n',
                encoding="utf-8",
            )
        configure = [
            cmake,
            "-S",
            str(work / "consumer-source"),
            "-G",
            "Ninja",
            f"-Dfiction_DIR={relocated.as_posix()}/lib/cmake/fiction",
        ]
        build = work / "consumer-build"
        run(
            *configure,
            "-B",
            build,
            "-DCMAKE_BUILD_TYPE=Release",
            f"-DCMAKE_PREFIX_PATH={shadow.as_posix()}",
            *(f"-D{dependency}_DIR={shadow.as_posix()}" for dependency in configs),
            "-Dtinyxml2_SHARED_LIBS=ON",
        )
        run(cmake, "--build", build, "--parallel", "2", "--verbose")
        run("ctest", "--test-dir", build, "--output-on-failure")

        if (relocated / "lib/cmake/fiction/FindZ3.cmake").is_file():
            run(
                *configure,
                "-B",
                work / "missing-z3-build",
                "-DEXPECT_MISSING_DEPENDENCY=Z3",
                "-DCMAKE_DISABLE_FIND_PACKAGE_Z3=ON",
            )

        for dependency, config in configs.items():
            directory = relocated / "lib/cmake" / dependency
            unavailable = directory.rename(work / f"unavailable-{dependency}")
            run(*configure, "-B", work / f"missing-{dependency}-build", f"-DEXPECT_MISSING_DEPENDENCY={dependency}")
            required = subprocess.run(
                [*configure, "-B", str(work / f"required-{dependency}-build")],
                check=False,
                capture_output=True,
                text=True,
            )
            diagnostic = required.stdout + required.stderr
            if required.returncode == 0 or config not in diagnostic:
                msg = f"Missing required {dependency} did not report failure:\n{diagnostic}"
                raise AssertionError(msg)
            unavailable.rename(directory)


if __name__ == "__main__":
    main()
