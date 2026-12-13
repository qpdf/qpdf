# Contributing to qpdf

Thank you for your interest in contributing to qpdf. Report bugs and request features at <https://github.com/qpdf/qpdf/issues>. To report a security vulnerability, follow [SECURITY.md](./SECURITY.md) instead. For general questions and discussion, use <https://github.com/qpdf/qpdf/discussions>.

This guide is written from the perspective of a human contributor, but its rules apply equally to AI contributions. Instructions for AI agents are in [AGENTS.md](./AGENTS.md).

This file holds the rules that changes to qpdf must follow. [README-developer.md](./README-developer.md) holds the procedures and reference material: building, running and adding tests, adding command-line options, and more. The end of this file says where to look for each.

## Before You Start

When a change depends on a decision you can't settle from the code, the documentation, or the issue, don't guess. Raise the question in the issue or the pull request rather than settling it quietly in the code.

## Compatibility

qpdf has many users, and with enough users, someone depends on every observable behavior. By default, preserve existing behavior: the API and ABI, command-line syntax, output, and the structure of the files qpdf writes. Fix behavior that is clearly wrong, such as a crash, a hang, incorrect output, or a violation of the PDF specification, and describe the change in the release notes. For anything in between, such as odd but harmless command-line parsing, keep the behavior and raise the question in the pull request. If you deliberately keep a bug for compatibility, say so in a comment.

When a change is something users need to know about, describe it in `manual/release-notes.rst` under the heading for the next release. If no such heading exists, preserve the `.. x.y.z: not yet released` line and create a new entry by bumping the patch version of the most recent release. Core maintainers will determine what the next version should be.

## Scope of a Change

Keep each change focused on its purpose, and don't mix in unrelated cleanups or style changes. When code your change touches doesn't follow these rules, bring that code up to them, with any needed refactoring in its own commit ahead of the change. A broader refactor, such as restructuring a class or changing conventions across many files, is likely to be declined unless you discuss it first with a maintainer in an issue or discussion.

## Commits

* Each commit has one purpose.

* Every commit builds and passes its tests.

* Mechanical changes and refactoring go in their own commits, ahead of the change that needs them, and change no behavior.

## Generated Files

If you change `CMakeLists.txt`, `manual/cli.rst`, or `job.yml`, run `./generate_auto_job --generate` and commit any files it changes, or CI fails at once. `job.sums` lists every file this applies to.

## Tests

All additions and behavior changes in qpdf should include corresponding tests. If you add or update
functionality, include tests in the same change request.

To learn how to add tests and run them, see "CI Testing" in [README-developer.md](./README-developer.md). If a test compares PDF files that qpdf writes, see "ZLIB COMPATIBILITY" there too.

### What to Test

* When you write code, write the tests it needs to show that it does what you intended. Writing them catches your own mistakes, and reading tests alongside the code is one of the best ways for a reviewer to understand its intent.

* Every test must be doing something. A test that exists only for coverage, or that mirrors the shape of the code without checking anything about correctness, is worse than no test, because it hides the lack of real coverage.

* Code that other tests already exercise usually doesn't need a unit test of its own. A unit test of trivial glue code that runs on many tested paths is harmful: if those paths stop using it, the unit test keeps it covered and hides that it is dead. A focused unit test of a tricky case is worth writing even when higher-level tests cover the code; a comment can say so.

* If your change alters the expected output of an existing test, make sure the new output is correct before you update the expected output, and explain the change in the pull request. Never update expected output just to make a test pass. The failure may show that the change shouldn't be made at all.

### Writing Good Tests

* Tests are code and follow the same standards. Factoring duplication into helper functions is fine; elaborate fixtures or scaffolding beyond what the test needs are not. Derive expected values independently, usually as literals, rather than by reimplementing the logic under test, which only shows that the code agrees with itself.

* What a test does should be apparent from its code. A comment gives the picture behind it: why the test exists when that isn't obvious, what state is expected at a key step, or what the test deliberately leaves out. Don't narrate the test. If a test pins your interpretation of something ambiguous, say so in the pull request so reviewers can check it.

* A good test checks outcomes and state, not interactions, so the code can usually be refactored without breaking it. A test that mirrors the code under test so closely that incidental changes break it won't expose errors; it locks them in. Mock-based tests are almost always like this, so avoid them.

* A test that only checks that a library works, rather than qpdf's code, adds little, unless it deliberately records an assumption that qpdf makes about the library.

### Coverage

Historically, test coverage was tracked with `QTC::TC` calls as described in the
[manual](https://qpdf.readthedocs.io/en/stable/contributing.html#coverage).

Coverage reporting is now provided primarily by Codecov, and Codecov reports are generated as
part of CI. If a `QTC::TC` call only duplicates information that Codecov already provides, do not
add it to new code, and remove it when you are updating nearby code. The Codecov report shows
coverage gaps, including in the changes a pull request makes, but it is informational and doesn't
fail the build.

Test coverage should be high, though 100% is not the aim. New code comes with tests that cover
it. Exceptions are rare and generally limited to cases that are impractical to exercise in CI, such
as highly platform-specific behavior, defensive paths that are not realistically reachable, or
runtime errors that are difficult to generate during testing. Don't build test machinery to reach
an internal error: a test that reaches a "can't happen" path shows that it can happen.

Intentional gaps in coverage should be clearly flagged and are preferably avoided to reduce noise in
coverage reports. For rare justified gaps, use helper functions such as
`util::no_ci_rt_error_if` or `util::internal_error_if` (defined in `Util.hh`) to make intent
explicit without adding noise to the coverage report.

Codecov has limits: it can show that code was exercised, but not necessarily that all paths through
a routine were tested. Keep using `QTC::TC` for path coverage in these cases:

* The `QTC::TC` call is the only executable statement in a branch.
* The optional third parameter is used.

## Comments

* A comment is warranted when a careful reader of the code alone would likely misjudge it: take it for a mistake, or change it in a way that breaks something. The comment says what that reader needs to know.

* Don't describe how things used to be. When the rationale for a current decision is non-obvious, write it as if it had been done that way from the start. A comment like "This code used to do xyz" is dead weight unless it carries explanatory load, such as explaining backward-compatibility code. Rationale for a change belongs in the commit message or the release notes. Words like "now", "instead", "no longer", and "anymore" are a sign of this.

* Keep comments concise. A comment is complete when it carries the required information; it does not need to state every related fact. Don't repeat what is documented elsewhere, such as API documentation, the manual, or nearby comments.

* Don't start a comment with an adjective phrase, as in "Long enough that a chance match is negligible." Such comments are hard to parse. Name what the comment describes, as in "Pick a long enough value for KEY that...". Fragments that start with a verb, a noun phrase, or a participle are fine.

* Don't repeat in a comment a value that the code determines, such as a named constant, a parameter, or a literal in the code itself. Reference the name, or leave the value out. Such comments go wrong silently when the value changes, as in `// wait 5 seconds` above `sleep(10)`.

* Don't remove a TODO comment unless you have done what it describes.

* In a multi-line TODO comment, indent continuation lines one space more than the start of `TODO` so IDEs highlight the whole comment:
  ```cpp
  // TODO: This is a
  //  multi-line TODO.
  ```

* In comments and documentation, don't refer to commits by hash, since hashes change when commits are rebased. A commit already on the main branch of `github.com/qpdf/qpdf` may be referred to by title and date.

## Coding Rules

* Code is formatted with clang-format. See .clang-format and the
  "Code Formatting" section in manual/contributing.rst for details.
  See also "CODE FORMATTING" in [README-developer.md](./README-developer.md).

* Use std::to_string instead of QUtil::int_to_string et al

* Use of assert:

  * Test code: #include <qpdf/assert_test.h> first.
  * Debug code: #include <qpdf/assert_debug.h> first and use
    qpdf_assert_debug instead of assert. Note that <qpdf/Util.hh>
    includes assert_debug.h. Include this instead if 'At most one
    qpdf/assert header ...' errors are encountered, especially when
    using assert in private header files.
  * Use 'qpdf_expect', 'qpdf_static_expect', 'qpdf_ensures' and
    'qpdf_invariant' to document pre/post-conditions and invariants.
    This requires inclusion of 'assert_debug.h' or 'Util.hh'. Remember
    that these (except for 'qpdf_static_expect') are only checked in
    debug builds.
  * Use 'util::assertion' when checks should also be carried out in
    release code in preference to throwing logic_errors directly
    unless it is practical and desirable to test violations during
    CI testing. This avoids obscuring genuine gaps in coverage with
    noise generated by unreachable sanity checks.

  These rules are enforced by the check-assert test. This practices
  serves to

  * remind us that assert in release code disappears and so should only
    be used to document pre/post conditions and invariants, and for
    sanity checks during development and testing; when doing so use
    a Debug build configuration.

  * protect us from using assert in test code without explicitly
    removing the NDEBUG definition, since that would cause the assert
    not to actually be testing anything in non-Debug build
    configurations.

  Prior to 12.3 assert_test.h and assert_debug.h shared the same header
  guard, which prevented the simultaneous inclusion of both headers.
  This was changed to permit the CI testing of private-API methods
  without loosing the use of assertions in private header files.

* In a source file, include the header file that declares the source
  class first followed by a blank line. If a config file is needed
  first, put a blank line between that and the header followed by
  another blank line. This assures that each header file is included
  first at least once, thereby ensuring that it explicitly includes
  all the headers it needs, which in turn alleviates lots of header
  ordering problems. The blank line ensures that formatters don't
  mess this up by resorting the headers.

* Avoid atoi. Use QUtil::string_to_int instead. It does
  overflow/underflow checking.

* Avoid certain functions that tend to be macros or create compilation
  errors on some platforms. Known cases: strcasecmp, abs. Avoid min
  and max. If needed, std::min and std::max are okay to use in C++
  code with <algorithm> included.

* Remember to avoid using `operator[]` with `std::string` or
  `std::vector`. Instead, use `at()`. See README-hardening.md for
  details.

* Use QIntC for type conversions -- see casting policy in docs.

* Remember to imbue ostringstreams with std::locale::classic() before
  outputting numbers. This protects against the user's global locale
  altering otherwise deterministic values. (See github issue #459.)
  One could argue that error messages containing numbers should
  respect the user's locale, but I think it's more important for
  output to be consistent, since the messages in question are not
  really targeted at the end user.

* Use QPDF_DLL on all methods that are to be exported in the shared
  library/DLL. Use QPDF_DLL_CLASS for all classes whose type
  information is needed. This is important for classes that are used
  as exceptions, subclassed, or tested with dynamic_cast across the
  the shared object boundary (or "shared library boundary" -- we may
  use either term in comments and documentation). In particular,
  anything new derived from Pipeline or InputSource should be marked
  with QPDF_DLL_CLASS. We shouldn't need to do it for QPDFObjectHelper
  or QPDFDocumentHelper subclasses since there's no reason to use
  dynamic_cast with those, but doing it anyway may help with some
  strange cases for mingw or with some code generators that may
  systematically do this for other reasons.

  IMPORTANT NOTE ABOUT QPDF_DLL_CLASS: On mingw, the vtable for a
  class with some virtual methods and no pure virtual methods seems
  often (always?) not to be generated if the destructor is inline or
  declared with `= default`. Therefore, for any class that is intended
  to be used as a base class and doesn't contain any pure virtual
  methods, you must declare the destructor in the header without
  `= default` and provide a non-inline implementation in the source
  file. Add this comment to the implementation:

    ```cpp
    // Must be explicit and not inline -- see QPDF_DLL_CLASS in
    // CONTRIBUTING.md
    ```

* Put private member variables in std::unique_ptr<Members> for all
  public classes. Forward declare Members in the header file and define
  Members in the implementation file. One of the major benefits of
  defining Members in the implementation file is that it makes it easier
  to use private classes as data members and simplifies the include order.
  Remember that Members must be fully defined before the destructor of the
  main class. For an example of this pattern see class JSONHandler.

  Exception: indirection through std::unique_ptr<Members> incurs an overhead,
  so don't do it for:
  * (especially private) classes that are copied a lot, like QPDFObjectHandle
    and QPDFObject.
  * classes that are a shared pointer to another class, such as QPDFObjectHandle
    or JSON.

  For exported classes that do not use the member pattern for performance
  reasons it is worth considering adding a std::unique_ptr to an empty Members
  class initialized to nullptr to give the flexibility to add data members
  without breaking the ABI.

  Note that, as of qpdf 11, many public classes use `std::shared_ptr`
  instead. Changing this to `std::unique_ptr` is ABI-breaking. If the
  class doesn't allow copying, we can switch it to std::unique_ptr and
  let that be the thing that prevents copying. If the intention is to
  allow the object to be copied by value and treated as if it were
  copied by reference, then `std::shared_ptr<Members>` should be used.
  The `JSON` class is an example of this. As a rule, we should avoid
  this design pattern. It's better to make things non-copiable and to
  require explicit use of shared pointers, so going forward,
  `std::unique_ptr` should be preferred.

* Traversal of objects is expensive. It's worth adding some complexity
  to avoid needless traversals of objects.

* Avoid attaching too much metadata to objects and object handles
  since those have to get copied around a lot.

* Prefer std::string_view to std::string const& and char const*.

  * Where functions rely on strings being null-terminated, std::string_view may not be appropriate.

  * For return values, consider whether returning a string_view is safe or whether it is more appropriate
    to return a std::string or std::string const&, especially in the public API.

  * NEVER replace a std::string const& return value with std::string_view in the public API.


## Conventions for New Code in libqpdf

These conventions are the current direction for new code in `libqpdf`. For examples, see the `FormNode` class in `libqpdf/qpdf/AcroForm.hh`.

1. **PIMPL Pattern**: New public classes should use the PIMPL (Pointer to Implementation) pattern
   with a full implementation class. See `QPDFAcroFormDocumentHelper::Members` as an example.
2. **Avoid `this->`**: Do not use `this->` and remove it when updating existing code.
3. **QTC::TC Calls**: Remove simple `QTC::TC` calls (those with 2 parameters) unless they are the
   only executable statement in a branch.
   - When removing a `QTC::TC` call:
      - Use the first parameter to find the corresponding `.testcov` file.
      - Remove the line in the `.testcov` (or related coverage file) that includes the second
        parameter.
4. **Doxygen Comments**: Use `///` style comments with appropriate tags (`@brief`, `@param`,
   `@return`, `@tparam`, `@since`).
   ```cpp
   /// @brief Retrieves the field value.
   ///
   /// @param inherit If true, traverse parent hierarchy.
   /// @return The field value or empty string if not found.
   std::string value() const;
   ```
5. **Member Variables**: Use trailing underscores for member variables (e.g., `cache_valid_`,
   `fields_`).
6. **Naming Conventions**:
   - Use `snake_case` for new function and variable names (e.g., `fully_qualified_name()`,
     `root_field()`).
   - **Exception**: PDF dictionary entry accessors and variables use the exact capitalization from
     the PDF spec (e.g., `FT()`, `TU()`, `DV()` for `/FT`, `/TU`, `/DV`).
   - Legacy class names often start with `QPDF` (e.g., `QPDFParser`) and should be preserved.
   - New classes should be defined in namespace `qpdf`; in `.cc` files, add
     `using namespace qpdf;` after includes unless no `qpdf` symbols are used.
7. **Getters/Setters**: Simple getters/setters use the attribute name without "get" or "set"
   prefixes:
   ```cpp
   String TU() const { return {get("/TU")}; }
   ```
   Note: Names like `setFieldAttribute()` are legacy naming; new code should use `snake_case`
   (e.g., `set_field_attribute()`).

The qpdf API is being actively updated. Prefer the new internal APIs in code in the libqpdf and
libtests directories:

8. **New APIs are initially private** - New API additions are for internal qpdf use only
   initially. Do not use in code in other directories, e.g. examples
9. **Prefer typed handles** - Use `BaseHandle` methods and typed object handles (`Integer`,
   `Array`, `Dictionary`, `String`) over generic `QPDFObjectHandle`
10. **Prefer private API over public `QPDFObjectHandle` methods** - In `libqpdf/` and `libtests/`,
    use typed handles from `libqpdf/qpdf/QPDFObjectHandle_private.hh` or `BaseHandle` methods
    defined in `include/qpdf/ObjectHandle.hh` in preference to public `QPDFObjectHandle` methods:

    | Avoid (`QPDFObjectHandle`)    | Prefer                                     |
    |-------------------------------|--------------------------------------------|
    | `appendItem(item)`            | `Array(obj).push_back(item)`               |
    | `aitems()`                    | `for (auto item : Array(obj))`             |
    | `ditems()`                    | `for (auto& [k, v] : Dictionary(obj))`     |
    | `eraseItem(at)`               | `Array(obj).erase(at)`                     |
    | `getArrayAsVector()`          | `Array(obj)`                               |
    | `getArrayItem(n)`             | `obj[n]`                                   |
    | `getArrayNItems()`            | `size()`                                   |
    | `getDict()` (stream)          | `Stream(obj).getDict()`                    |
    | `getDictAsMap()`              | `Dictionary(obj)`                          |
    | `getIntValue()`               | `Integer(obj).value()`                     |
    | `getIntValueAsInt()`          | `Integer(obj).value<int>()`                |
    | `getKey(key)`                 | `obj[key]`                                 |
    | `getKeys()`                   | `Dictionary(obj)`                          |
    | `getName()`                   | `Name(obj).value()`                        |
    | `getStringValue()`            | `String(obj).value()`                      |
    | `getTypeCode()`               | `type_code()`                              |
    | `getUTF8Value()`              | `String(obj).utf8_value()`                 |
    | `hasKey(key)`                 | `contains(key)`                            |
    | `insertItem(at, item)`        | `Array(obj).insert(at, item)`              |
    | `isArray()`                   | `if (Array a = obj)`                       |
    | `isDictionary()`              | `if (Dictionary d = obj)`                  |
    | `isIndirect()`                | `indirect()`                               |
    | `isInteger()`                 | `if (Integer n = obj)`                     |
    | `isName()`                    | `if (Name n = obj)`                        |
    | `isNameAndEquals(name)`       | `Name(obj) == name`                        |
    | `isNull()`                    | `null()`                                   |
    | `isSameObjectAs(other)`       | `obj == other`                             |
    | `isStream()`                  | `if (Stream s = obj)`                      |
    | `isString()`                  | `if (String s = obj)`                      |
    | `removeKey(key)`              | `erase(key)`                               |
    | `replaceKey(key, value)`      | `replace(key, value)`                      |
    | `setArrayFromVector(items)`   | `Array(obj).setFromVector(items)`          |
    | `setArrayItem(n, oh)`         | `Array(obj).set(n, oh)`                    |

11. **Typed-handle control flow** - Prefer `if` initializers for typed extraction
    (e.g., `if (Stream stream = obj)`) and direct typed iteration
    (e.g., `for (Dictionary font: Array(...))`), unless this causes excessive nesting, or when
    the `if` part is long and the `else` part is short, especially if `else` exits. Avoid
    low-value typed-handle churn: don't pair generic probes with redundant recasts (for example,
    `isDictionary()` followed by `Dictionary dict = obj` in the same block, or repeated casts of
    the same object); extract once and reuse.
12. **Avoid single-use temporaries** - Don't introduce a named variable solely to pass it to one
    expression; use the value directly unless it aids readability or is reused.
13. **Minimize refactor scope**: When implementing a focused change, avoid unrelated style or
    structural refactors in the same edit unless explicitly requested.
14. **Use PIMPL pattern** - Prefer private implementation classes (`Members` classes) for
    internal use
15. **Array semantics** - Array methods treat scalars as single-element arrays and null as empty
    array (per PDF spec)
16. **Map semantics** - Map methods treat null values as missing entries (per PDF spec)
17. **Object references** - Methods often return references; avoid unnecessary copying but copy
    if reference may become stale
18. **Thread safety** - Object handles cannot be shared across threads

## Where to Find More

* Building qpdf and running the test suite: "ROUTINE DEVELOPMENT" in [README-developer.md](./README-developer.md).

* Formatting code: run `./format-code` before committing. See "Code Formatting" in the [manual](https://qpdf.readthedocs.io/en/stable/contributing.html#code-formatting) and "CODE FORMATTING" in [README-developer.md](./README-developer.md).

* Adding a test: "CI Testing" in [README-developer.md](./README-developer.md).

* Adding a command-line option: "HOW TO ADD A COMMAND-LINE ARGUMENT" in [README-developer.md](./README-developer.md).

* Deprecating part of the public API: "DEPRECATION" in [README-developer.md](./README-developer.md).

* Checking that the ABI hasn't changed: "ABI checks" in [README-developer.md](./README-developer.md).

* How the library is designed: "Design and Library Notes" in the [manual](https://qpdf.readthedocs.io/en/stable/design.html).

* Versions, releases, and fuzzing, which concern maintainers: [README-maintainer.md](./README-maintainer.md).
