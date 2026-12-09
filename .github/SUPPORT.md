# Support

If you are stuck with a problem using _fiction_ or have questions, please get in
touch at our [Issues] or [Discussions]. We'd love to help.

You can save time by following this procedure when reporting a problem:

- Do try to solve the problem on your own first.
- Search through past [Issues] and [Discussions] to see if someone else already
  had the same problem.
- Before filing a bug report, try to create a minimal reproducible example (MRE)
  that reproduces the problem. It is much easier to identify the cause for the
  problem if a handful of lines suffice to show that something is not working.

Use the [bug report form] to share the smallest input and command that reproduce
the problem, what you expected, and the actual output or error message. Include
your operating system and the version of _fiction_:

- **C++ checkout:** Run `git describe --tags --always --dirty` in the _fiction_ source tree.
- **Python:** Run `uv run --no-sync python -c "from importlib.metadata import version; print(version('mnt.pyfiction'))"` from the project that reproduces the problem.
- **CLI:** Enter `version` at the `fiction>` prompt. For a development build, also include the package version or Git revision.

You can also always reach us at
[nanotech.cda@xcit.tum.de](mailto:nanotech.cda@xcit.tum.de).

[Issues]: https://github.com/cda-tum/fiction/issues
[Discussions]: https://github.com/cda-tum/fiction/discussions
[bug report form]: https://github.com/cda-tum/fiction/issues/new?template=bug-report.yml
