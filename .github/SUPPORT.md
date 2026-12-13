# Support

## Questions and ideas

Check the [documentation] and search existing [issues] and [discussions] first.
Ask usage questions in [discussions] and use the [feature request form] to propose a change.

## Reporting a bug

Use the [bug report form] to share the smallest example that reproduces the problem.
Include your operating system, the _fiction_ version, the steps you took, and the expected and actual output.

- For a **C++ checkout**, run `git describe --tags --always --dirty` from the repository root.
- For **Python**, add `from importlib.metadata import version` and `print(version("mnt.pyfiction"))` to the reproducer.
- In the **CLI**, enter `version` at the `fiction>` prompt. For the development CLI, also include the package version or Git revision.

Report potential vulnerabilities through the [security policy]. You can reach the project team at
[nanotech.cda@xcit.tum.de](mailto:nanotech.cda@xcit.tum.de).

[documentation]: https://fiction.readthedocs.io/en/latest/
[issues]: https://github.com/cda-tum/fiction/issues
[discussions]: https://github.com/cda-tum/fiction/discussions
[bug report form]: https://github.com/cda-tum/fiction/issues/new?template=bug-report.yml
[feature request form]: https://github.com/cda-tum/fiction/issues/new?template=feature-request.yml
[security policy]: https://github.com/cda-tum/fiction/security/policy
