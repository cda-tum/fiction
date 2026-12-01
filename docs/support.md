# Support

For questions about using _fiction_, ask in [GitHub Discussions](https://github.com/cda-tum/fiction/discussions).
Mention what you want to design or simulate and whether you are using C++, Python, or the CLI.

If a command or API gives an unexpected result, search the [issue tracker](https://github.com/cda-tum/fiction/issues)
for the same symptom. To [report a bug](https://github.com/cda-tum/fiction/issues/new?template=bug-report.yml),
include your _fiction_ version, operating system, and the smallest input and command that reproduce it.
Describe what you expected and include the actual output or error message.

To find your version:

- **C++ checkout:** Run `git describe --tags --always --dirty` in the _fiction_ source tree.
- **Python:** In the environment that runs your script, run `python -c "from importlib.metadata import version; print(version('mnt.pyfiction'))"`.
- **CLI:** Enter `version` at the `fiction>` prompt. For a development build, also include the package version or Git revision.

You can also reach the project team at [nanotech.cda@xcit.tum.de](mailto:nanotech.cda@xcit.tum.de).
