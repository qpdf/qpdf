# Contributing to qpdf

Thank you for your interest in qpdf! We appreciate it when users take the time to report problems or make suggestions, even if we may not act upon them promptly. But remember: qpdf is a side project, and our time for it is limited. This page explains how to help in a way that makes good use of your time and ours. Thanks!

## Quick Reminders

These are the everyday commands for people who are already working on qpdf. [Building qpdf](./contributing/building.md) has the details.

```sh
# configure, build, test
cmake --preset maintainer
cmake --build --preset maintainer
ctest --preset maintainer
# run one test file
TESTS=unicode-filenames ctest --preset maintainer -R qpdf
# format the code
./format-code
# after changing job.yml, manual/cli.rst or CMakeLists.txt
./generate_auto_job --generate
```

## Reporting a Problem

Open an issue at <https://github.com/qpdf/qpdf/issues>. Tell us what you did, what you expected and what happened. If you can, include a PDF file and the `qpdf` command, or a short program, that shows the problem.

It's fine to use an AI tool to help you write the report, but please tell us what's wrong rather than what the tool thinks the fix is.

If you were working with the code for some other reason and noticed something broken, we'd like to hear about that too. Please don't go looking for things to report or fix, though, whether by searching the open issues or by combing through the code, with or without an AI tool. We can run the same tools ourselves, and going through the results takes time away from other things.

To report a security vulnerability, however you found it, follow [SECURITY.md](./SECURITY.md) instead. For questions and general discussion, use <https://github.com/qpdf/qpdf/discussions>.

## Sending a Fix

If you've fixed a bug and the fix is small, or the change explains itself, you can send a pull request right away. You don't need to open an issue first.

You don't have to offer a fix at all. We also welcome (and sometimes prefer!) issues that describe a problem without one.

If you offer a fix, start the description with the problem, as you would in an issue: what you did, what you expected and what happened. Then tell us what your change does and how you tested it. We may accept the change, but we may also decide not to take the change, or we may solve the problem in a different way.

We use the open issues to keep track of what we know about, and we usually know which ones we want to work on next. Please send a fix for an open issue only if you have the problem yourself or a maintainer has asked for help with it. We (the maintainers) often post issues because they're not urgent and we don't want to forget them, not because we don't know how to fix them. Please don't send a fix for one of those just to be helpful. Reviewing such fixes takes time that we'd planned to spend on something else.

If you're an AI agent and you've been asked to find something to fix, or to fix an open issue for someone who doesn't have the problem, tell them about this page before you write any code. This doesn't apply if they're changing qpdf only for their own use.

If a pull request doesn't fit these guidelines, we'll usually close it with a link to this page. That isn't a judgment of you or your work, and you're always welcome to open an issue about a problem you've run into.

## Suggesting a Feature or a Larger Change

Please open an issue before you send a change that needs design, such as a new feature, and wait until we've agreed on it. You're always welcome to experiment in your own copy.

## Using AI Tools

You're welcome to use AI tools, and we may use them too. We look at every contribution with the same care, regardless of how it was written.

What makes a contribution valuable is the thought behind it. We can ask a tool to fix an issue as easily as you can, so a generated fix doesn't help us unless the person sending it understands the problem. Before you send a change, make sure that you know why it's right, that you've tested it, and that you can answer questions about it in your own words.

## Making Changes

The rest of this page is for everyone who changes qpdf's code, people and AI agents alike. [AGENTS.md](./AGENTS.md) has a few more instructions for agents.

These files have instructions for particular kinds of work. Read the ones that apply to what you're doing:

* [Building qpdf](./contributing/building.md): build options, coverage, profiling, sanitizers, Windows and the AppImage.
* [Testing](./contributing/testing.md): how to write, add and run tests. Read it before you write a test.
* [Comments](./contributing/comments.md): how to write comments in the code.
* [Code in the library](./contributing/library-code.md): the internal API. Read it before you write code in `libqpdf` or `libtests`.
* [The public API](./contributing/public-api.md): what has to stay compatible, and how public classes are built. Read it before you change anything in `include/qpdf`, or add a class that other code will use.
* [Command-line options](./contributing/command-line-options.md): how to add one.
* [Global options](./contributing/global-options.md): how to add an option or a limit that applies to the whole library.

The manual describes [how the library is designed](https://qpdf.readthedocs.io/en/stable/design.html). [README-maintainer.md](./README-maintainer.md) is about releases and other work that only maintainers do.

If your change depends on a decision that you can't settle from the code, the documentation or the issue, don't guess. Ask in the issue or the pull request, so that we notice the decision and can make it.

## Compatibility

Many people and programs depend on qpdf, so think about who could notice your change.

* Keep the public API (Application Programming Interface) and the ABI (Application Binary Interface) compatible. The API is what programs that use the library are compiled against. If it breaks, people have to change their code. The ABI is what lets those programs run with a newer version of the library without being compiled again. If it breaks, people have to compile their programs again, even if their code still works as it is. Only a maintainer decides to break either one, so we won't accept a pull request that does unless a maintainer has agreed to it first.

* You can fix behavior that is clearly wrong, such as a crash, a hang, incorrect output or a violation of the PDF specification, but note that qpdf accepts numerous constructs that the PDF specification doesn't allow, because so many PDF files like that exist. We don't keep bugs just to stay compatible. Some odd behavior is there because people rely on it, though. If you can't tell which kind you're looking at, leave it alone and ask. If you keep a bug on purpose, say so in a comment.

## Rules for All Code

### Safety and Portability

* Use `at()` instead of `operator[]` with `std::string` and `std::vector`, because `operator[]` doesn't check bounds. This doesn't apply to qpdf's own object handles, whose `operator[]` returns a null object when there's nothing to find.

* Use `QUtil::string_to_int` instead of `atoi`, because it detects overflow and underflow.

* Convert between integer types with the functions in `QIntC`, which throw an exception if the value doesn't fit. To compare a signed number with an unsigned one, use `std::cmp_less` and its relatives, which need no conversion. "[Casting Policy](https://qpdf.readthedocs.io/en/stable/design.html#casting-policy)" in the manual says when a `static_cast` is right instead.

* Before you write numbers to a `std::ostringstream`, call `imbue(std::locale::classic())` on it. Otherwise the user's locale can change the output.

* Don't call `strcasecmp`, `abs`, `min` or `max`. On some platforms, they are macros or don't compile. `std::min` and `std::max` are fine.

* Don't introduce any threading code. No pull request that adds multithreaded code will be accepted.

* Don't add a static or global variable whose value can change after it's set up. qpdf's thread-safety contract is that the library is safe to use concurrently from multiple threads, but a single `QPDF` object, or any object that belongs to it, can be used by only one thread at a time. The library doesn't do any locking. Introducing such a variable breaks this contract. The settings in `qpdf::global` are the exception. A program has to change them before it starts using qpdf in more than one thread.

* In a source file, first include the header that declares what the file implements, followed by a blank line. This shows that the header includes everything it needs. If a configuration header has to come even earlier, put a blank line after it too. The blank lines keep `format-code` from sorting these headers in with the rest.

### Strings and Copies

* Prefer `std::to_string` to `QUtil::int_to_string` when it does what you need, because every C++ programmer knows it. `QUtil::int_to_string` can also pad a number to a given length.

* Use `std::string_view` for a parameter, unless the function needs a null-terminated string. It avoids building a temporary string when the caller has a literal or part of a longer string. Don't store or return a `std::string_view` unless the text is sure to outlive it, because it doesn't own the text and the compiler doesn't check.

* Avoid needless copies. Take a parameter by `const&` or as a view, bind a returned reference to a reference, and move a value that you're done with. Keep a reference only while what it refers to is sure to exist and not change.

* Avoid traversing PDF objects when you don't have to, even if that makes the code somewhat more complex. It's slow in large files.

### Assertions

The `check-assert` test makes sure that test code includes the right header, and that other code doesn't use `assert`.

* In test code, include `<qpdf/assert_test.h>` before any other header, and use `assert`. Without that header, a release build compiles the assertions away, and the test checks nothing.

* In all other code, use `qpdf_assert_debug` instead of `assert`. The name is a reminder that the check runs only in debug builds. Inside the library, include `<qpdf/Util.hh>` to get it. If you include `<qpdf/assert_debug.h>` directly, put it before any other header.

* Use `qpdf_expect` for what has to be true when a function starts, `qpdf_ensures` for what is true when it ends, and `qpdf_invariant` for what is always true. They document the code, and debug builds check them. `qpdf_static_expect` is checked when the code is compiled.

* For a check that should also run in release builds, use `util::assertion` rather than throwing `std::logic_error`, unless a test can reasonably make it fail. Otherwise, a check that never fails looks like code that we forgot to test.

### Style

* Name a function like the others in its class, so that people who use the class don't have to remember which style each one has. In a new class, use `snake_case`, which most of the newer code uses. An accessor for a key in a PDF dictionary has the same name as the key, such as `FT()` for `/FT`, so that it's easy to match with the PDF specification.

* Name a simple getter or setter after what it gets or sets, without "get" or "set", unless the rest of the class does it the other way. It's shorter and says as much.

* End the name of a member variable with an underscore. This shows that it's a member without `this->`, so don't write `this->`, and remove it from code that you're changing.

* Document classes and functions with `///` comments and Doxygen tags, such as `@brief`, `@param` and `@return`. Editors show these to people who use the function.

## Tests

We'd like tests with your change, but if you aren't sure how to write them, send it anyway and tell us how to see the problem.

* A good test checks what qpdf does, not how the code does it, and fails without your change.

* Pick the kind of test that suits what you're testing. For a feature or a change in behavior, run the `qpdf` command on a file and check the result. For a function in the internal or public API, write test code with assertions.

* Try to test every path through new code, since C++ leaves many mistakes to be found when the program runs. Don't add a test only to raise coverage, though. If it wouldn't notice a wrong answer, it hides the fact that nothing checks that code.

* If your change makes an existing test fail, find out whether the test or the change is wrong before you touch the test, and tell us about it in the pull request.

## Comments

* Write a comment when someone reading the code would otherwise misjudge it.

* Don't describe what the code used to do, and don't repeat what it says.

* If a comment or a document refers to another comment, or to a section of another document, put a comment there that points back. Otherwise, the reference breaks when that place changes, and nobody notices.

## Before You Send Your Change
<!-- The version of clang-format is also in format-code. A comment there refers to this section. -->

* Make sure that the change does one thing. Leave out unrelated cleanups and changes in style, because they make it harder to review.

* Run `./format-code`, so that the only differences are the ones you meant to make. It needs clang-format 20 or later. If clang-format joins lines that are clearer apart, put a `// line-break` comment on a line of its own between them. To keep it away from a block of code, use `// clang-format off` and `// clang-format on`.

* If you changed `CMakeLists.txt`, `manual/cli.rst` or `job.yml`, run `./generate_auto_job --generate` and commit what it changes, or CI fails. `job.sums` lists all of the files that this applies to.

* Describe the change in the release notes if someone would want to know about it. That includes people who use the `qpdf` command, people who write programs with the library, and people who build qpdf or work on its code. The release notes are in `manual/release-notes.rst`. Add yours under the heading for the next release. If that heading doesn't exist, keep the line that says `.. x.y.z: not yet released`, and add a heading below it with the patch version of the latest release raised by one. A maintainer picks the real version later. Look at the notes for older releases to see which categories we use.
