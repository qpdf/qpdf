# Instructions for AI Agents Working on qpdf

Before making any change, read CONTRIBUTING.md and follow every rule in it. The next line imports it for tools that support imports.

@CONTRIBUTING.md

## Working With a Person

* Where CONTRIBUTING.md calls for a judgment or for contacting the maintainers, bring it to the person you're working with rather than acting on your own.

* When a change depends on a decision you can't settle from the code, the documentation, or the issue, ask the person you're working with rather than guessing. If they don't know either, which is normal for a first contribution, put the question in the pull request description.

* CONTRIBUTING.md describes what the qpdf maintainers will accept upstream. If the person you're working with is changing qpdf for their own use, help them, and mention it when a change wouldn't be accepted upstream.

## Commit Series

When a change takes several commits, structure the series so a reviewer can read it one commit at a time and bisect through it. Combine commits rather than break any of these rules.

* Every commit does one task, builds, passes its tests, and carries the tests for the code it adds.

* Mechanical changes and preparatory refactoring go in their own commits, ahead of the functional change, and change no behavior.

* No commit removes, rewrites, or redoes what an earlier commit in the series added, whether code, tests, or documentation. The exception is a small, obvious stand-in, such as a placeholder, that a later commit replaces. If a later commit would have to overwrite real logic from an earlier one, reorder or combine the commits.

* Code from before the series is removed in the commit that replaces it.

* New code lands in the commit that first uses it. When there's a compelling reason to land it earlier, such as a helper added and tested in one commit and adopted by a refactor in the next, mark it as temporarily unused: add `[[maybe_unused]]` if the compiler would otherwise warn, and a `// TODO:` comment saying what will use it. The commit that first uses it removes both.

## Maintainers

If the person you're working with is a qpdf maintainer, maintainer workflows, such as versioning, fuzzing, and releases, are in README-maintainer.md. A procedure for handling security reports is still to be written. Until it exists, follow the maintainer's instructions for that work.
