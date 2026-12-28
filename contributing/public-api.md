# The Public API

This page is about the headers in `include/qpdf`, which are installed with qpdf, and the functions and classes that they declare. Other programs depend on them.

## Adding to the API

Add something to the public API only if it's meant for programs that use the library. Once it's released, we have to keep it working, even if we later think of a better way. If you only need it somewhere else in the library, see "[The Internal API](./library-code.md#the-internal-api)" for how to share it without making it public.

When you add something, think about whether programs that use the C API need it too. The C API is declared in `include/qpdf/qpdf-c.h`, and people use it from other languages as well as from C. An exception must not leave a function of the C API, because a C program can't catch it. The helper functions in `libqpdf/qpdf-c.cc`, such as `trap_errors`, take care of that.

## Staying Compatible

Reminder: the API (Application Programming Interface) is the shape of the interface as a programmer sees it. A breaking change to the API causes a program that uses that API to fail to compile. The ABI (Application Binary Interface) is the shape of the interface as the linker and operating system (runtime loader) see it. A breaking change to the ABI without a change to the major version results in a new shared library with the same internal version. A program that was linked with an older build of the library will fail to start or to run with incorrect behavior when the library is replaced. It is also possible to break the API or ABI in ways that the compiler, linker, and loader can't detect.

qpdf uses semantic versioning (major.minor.patch), with the usual rules:

* Incompatible changes to the API or ABI always require increasing the *major* version.
* Additions to the API or ABI always require increasing the *minor* version.
* Other code changes require increasing the *patch* version.

qpdf's release process checks that these rules are followed, but [the check](#checking-the-abi) can't catch everything.

Only a core qpdf maintainer may decide to break the API or ABI. Breaking the API should be done very sparingly, and only when the old API is causing some kind of problem.

### Rules During Normal Development

During normal development, the API and ABI remain compatible. No changes are allowed that require a change to the major version. Additions to the API will be scrutinized, because once something's there, we have to live with it.

Don't remove or rename anything in the public API, such as a function, a class or a constant. Programs that use it would no longer compile, and those that were compiled earlier might not start. If something shouldn't be used anymore, [deprecate it](#deprecating-something).

These changes break the ABI, even though programs that use the library usually don't have to change any code:

* **Changing the parameters of a function, or whether it is `const`.** These are part of the name that the linker looks for, so old programs don't find the function. This is true even if you only add a parameter with a default value. Instead, add an overloaded function (a function with the same name) whose signature is identical up to any added parameters. Giving the added parameters default values won't work, because then the compiler can't tell which function a call without them means. Put a comment that starts with `ABI:` near the functions if you do this, as discussed [below](#opening-an-abi-window).

* **Changing what a function returns.** With most compilers, the return type isn't part of that name, so an old program still finds the function and then misreads the result.

* **Adding, removing or reordering the data members of a class.** Programs that create an object of that class have its size and layout compiled into them. The section on [private data](#private-data) says how to avoid this problem.

* **Adding, removing or reordering virtual functions.** Programs find a virtual function by its position in a table, and classes that are derived from yours have their own copies of that table.

Be careful with inline functions (when the body of a function is in a header), too. They're compiled into the programs that call them, so programs that aren't compiled again keep using the old version. Both versions have to work with the new library.

The following changes are *never* allowed:

* **Changing the meaning of something without changing the API.** An example is changing the way qpdf responds to a particular parameter. After this kind of change, old programs still compile and link properly, but their behavior silently changes. This is the worst kind of thing you can do to a library user. If an old value or meaning is broken, you must also *change the name of something* to force the caller to adjust their code.

* **Changing the value of a constant in an `enum`.** Old programs have the number compiled into them. Put a new constant where it doesn't change the others. Nothing prevents a program from relying on the numerical value of the enum, so someone may have written code that would break even if recompiled. This goes for any numerical constant that carries meaning in the API, so it matters for bit flags as well. This is a special case of changing the meaning without changing the API.

* **Changing the return value to an assignment-compatible type.** The program still compiles, but previously correct code may suddenly contain a reference to freed data without any hint from the compiler. Here are some examples:

  * From `std::string` to `std::string const&`: `auto const& s = f()` used to keep the returned string alive for as long as `s`. After the change, `s` refers to a string that belongs to something else.
  * From `std::string const&` to `std::string_view`: `auto s = f()` used to make a copy of the string. After the change, `s` refers to the original text.

### Opening an ABI Window

Before a major version update, qpdf maintainers open an "ABI window" during which ABI-breaking changes are allowed freely and API-breaking changes are allowed with careful consideration. This is how we find the changes to make during an ABI window:

* Search for `ABI` in source and header files. We sometimes put reminders for ABI changes we plan to make. The most common example is changing an overloaded function that's identical to another one except for added parameters to a single function with optional parameters. This is ABI-breaking but not API-breaking, so it's allowed during an ABI window.
* Search for `[[deprecated` to find deprecated APIs that can be removed.
* Search for issues, pull requests, and discussions with the `abi` label.
* Check the discussion "qpdf X planning", where X is the next major version. It should have the `abi` label. As an example, qpdf 12 had this discussion: <https://github.com/qpdf/qpdf/discussions/785>. We don't always create a discussion.

ABI-breaking and API-breaking changes are not accepted in pull requests without prior discussion with maintainers.

## Deprecating Something

If a function shouldn't be used anymore, it is deprecated first and stays until a maintainer removes it in a new major version. It still works, but the compiler warns about it. That gives people time to change their code. Say what to use instead:

```cpp
[[deprecated("use json_out_schema(version)")]] static std::string QPDF_DLL json_out_schema_v1();
```

Describe it in the release notes, and stop using the function in qpdf's own code. The `maintainer` preset turns warnings into errors, so the compiler finds those calls for you.

Keep testing the function for as long as it exists. This turns off the warning in a test:

```cpp
#ifdef _MSC_VER
# pragma warning(disable : 4996)
#endif
#if (defined(__GNUC__) || defined(__clang__))
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
    // Call the deprecated function here.
#if (defined(__GNUC__) || defined(__clang__))
# pragma GCC diagnostic pop
#endif
```

## Exporting Functions and Classes

A program can use only what the shared library exports, and qpdf exports only what is marked. The long comment in `include/qpdf/DLL.h` explains how this works on each platform.

* Put `QPDF_DLL` on every public function that is implemented in a source file. If you forget, programs that call the function don't link. A test in `libtests` won't catch this, because those programs don't use the shared library. An example or a test in `qpdf/test_driver.cc` will. Don't write tests whose only purpose is to make sure you used `QPDF_DLL`.

* Put `QPDF_DLL_CLASS` on a class if other programs may derive from it, catch it as an exception or use `dynamic_cast` with it. These need the type information of the class, which has to be the same in the program and in the library. Always put it on classes that are derived from `Pipeline` or `InputSource`.

* If a class has virtual functions, but none of them are pure virtual (`= 0`), and other classes may be derived from it, declare its destructor in the header without `= default`, and implement it in the source file with this comment:

  ```cpp
  // Must be explicit and not inline -- see QPDF_DLL_CLASS in DLL.h
  Pl_Count::~Pl_Count() = default;
  ```

  Otherwise, the library may not contain the table of the class's virtual functions on some systems. The comment in `DLL.h` explains why.

## Private Data

Keep the private data of a public class in a class of its own, called `Members`. In the header, only declare it:

```cpp
class QPDF_DLL_CLASS Pl_Count: public Pipeline
{
  public:
    QPDF_DLL
    Pl_Count(char const* identifier, Pipeline* next);
    QPDF_DLL
    ~Pl_Count() override;
    // ...

  private:
    class Members;

    std::unique_ptr<Members> m;
};
```

Define it in the source file, above the constructors and the destructor:

```cpp
class Pl_Count::Members
{
  public:
    Members() = default;
    Members(Members const&) = delete;
    ~Members() = default;

    qpdf_offset_t count{0};
    unsigned char last_char{'\0'};
};

Pl_Count::Pl_Count(char const* identifier, Pipeline* next) :
    Pipeline(identifier, next),
    m(std::make_unique<Members>())
{
}
```

You can then add and change data without breaking the ABI, because the public class only holds a pointer. The data can also use the library's private classes, since programs that use the header never see it. The pointer is called `m` in every class, without the underscore that other member variables have.

* Use `std::unique_ptr` in new classes. It keeps the class from being copied by accident. Someone who wants to share an object can put it in a `std::shared_ptr`, and then anyone who reads that code can see that it's shared.

* Many older classes use `std::shared_ptr<Members>`, so copies of an object share its data. Leave them as they are, because changing them breaks the ABI. Maintainers may convert them during an ABI window if appropriate.

* Don't use `Members` for a small class that is created or copied a lot, such as `QPDFObjGen`, because each object would need its own memory allocation. Don't use it either for a class that is only a wrapper around a shared pointer, such as `QPDFObjectHandle`. Say why in a comment.

* In a class like that, consider adding a `std::shared_ptr` to an empty `Members` class, and leave it null. If the class needs more data someday, there is a place for it that doesn't break the ABI. A `std::unique_ptr` doesn't work here, because it would keep the class from being copied.

## Checking the ABI
<!-- README-maintainer.md refers to this section -->

You don't have to do this for every change, but it's a good idea if you've changed a class in `include/qpdf`. A maintainer does it before each release. You need [castxml](https://github.com/CastXML/CastXML), and everything has to be committed. This compares the latest commit with version 12.4.4. Use the tag of the latest release:

```sh
SKIP_PERF=1 ./abi-perf-test v12.4.4 @
```

It builds both versions in `/tmp/check-abi`, and then does the following:

* It compares the names of the functions that the two libraries export.
* It compares the sizes of the public classes.
* It runs the old version's test suite with the old programs and the new library. Some tests may fail only because qpdf's behavior or output has changed, so look at each failure. `SKIP_TESTS=1` skips this step.

Without `SKIP_PERF=1`, it also compares the speed of the two versions, which needs a directory of PDF files called `performance-test-files` next to your source tree.

If you've added a public function, the comparison lists it, says that the minor version must be bumped, and stops before the tests. That's expected. A maintainer sets the version.

Even if the check passes, it can miss some changes:

* a function that returns a different type
* a data member with a different type but the same size, or members in a different order
* virtual functions that were added or reordered
* a parameter or a constant that means something other than it did before

Some of those kinds of mistakes will cause test failures, but some will show up only when users' programs break.
