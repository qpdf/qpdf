# Global Options

This page is about adding a setting that applies to the whole library rather than to one document. Programs reach these settings through the functions in `include/qpdf/global.hh`, and C programs through `qpdf_global_get_uint32` and `qpdf_global_set_uint32`. If a maintainer hasn't agreed to the setting yet, please open an issue first.

These are the kinds of settings:

* An **option** turns something on or off. For example, inspection mode turns off some of qpdf's automatic repairs.
* A **limit** protects qpdf from damaged or malicious files. For example, there is a limit on how deeply objects may be nested.
* A **state** item can only be read. For example, qpdf counts how many times a limit was exceeded.

## Before You Add One

If different documents could need different values, don't add a global setting. Add a function to `QPDF` or to another class, as `QPDF::setMaxWarnings` does. A program that works on several files at a time can't give each one its own value of a global setting. If you also want a default for all documents, a global setting can provide it, as `doc_max_warnings` does for that function.

Nothing protects these settings from being used by several threads at a time, so a program has to change them before it uses qpdf in more than one thread. The library itself must not change an option or a limit while it's working on a file. If you add something that the library does change, such as a counter, make it a `std::atomic`, because threads may be working on different files.

## Adding a Setting

- Add a constant to `qpdf_param_e` in `include/qpdf/Constants.h`. The constants are grouped by what they are for. Put yours at the end of its group, so that no other value changes. Once it's released, its value can't change either, even at the time of a major release.

- Add a variable to the `Options` class or the `Limits` class in `libqpdf/qpdf/global_private.hh`, with a function that reads it and one that sets it. Its first value is the default. Code inside the library uses these functions. The C functions pass every value as a `uint32_t`, so if you use another type, make sure that the value always fits.

- Add a case for your constant to `qpdf_global_get_uint32` and to `qpdf_global_set_uint32` in `libqpdf/global.cc`. If you forget one, everything still compiles, but the functions in `global.hh` throw `std::logic_error`.

- Add an inline function that reads the setting and one that changes it to `include/qpdf/global.hh`, in the namespace `options` or `limits`. Copy the form of the ones that are there. In the comments, give the default and say what a value of 0 means, because in many limits it means that there is no limit. If an option can't be turned off again, say that too. After `@since`, put the next minor version, because adding to the API requires one.

- If people should be able to change the setting from the command line, add an option to the table called `global` in `job.yml`, as described in [Command-Line Options](./command-line-options.md). The function that you implement in `QPDFJob_config.cc` belongs to `QPDFJob::GlobalConfig`. It changes the setting right away and for the whole program, not only for that job.

- Test it, as described [below](#testing-a-setting).

- Describe it in the release notes. This matters more than usual, because the check that we run before a release doesn't notice a new setting. The functions in `global.hh` are inline, so the library doesn't export anything new. The release notes are how a maintainer knows to raise the minor version.

A state item needs less. Leave out everything that sets it, and put the function that reads it directly in the namespace `qpdf::global`.

## Limits

* **When a file exceeds the limit, issue a warning that names the limit, and call `Limits::error()`.** This is what counts the errors. If there are any, the `qpdf` command tells people that some limits can be changed and where to read about it.

* **Decide whether people can turn the limit off along with the others.** `default_limits(false)`, or `--no-default-limits` on the command line, turns off the limits that qpdf sets by default, for people whose files are unusual but valid. If your limit has a default, add it to `Limits::disable_defaults()`. That function must not change a limit that the program has set itself, so you also need a variable that records this, like `parser_max_errors_set_`.

* **If qpdf could crash without the limit, don't let people turn it off that way.** The limit on nesting is an example, because without it, a file could make qpdf run out of stack space. Say so in the comment and in the manual.

* **Consider a lower value for fuzzing.** Fuzzers run qpdf on huge numbers of damaged files, so they need limits that would be too strict for real ones. `Options::fuzz_mode` in `libqpdf/global.cc` sets them.

## Testing a Setting

Test the functions in `libtests/global.cc`. Check the default, and check that you get back the value that you set. For a limit, also check that `default_limits(false)` turns it off if it should, and that it doesn't change a value that was set first. A setting keeps its value until the program ends, so to start from the defaults, add a numbered function, because each one is run separately.

That shows only that the value is stored. To show that it does something, test what it changes. If it can be set on the command line, add a test to `qpdf/qtest/global.test` that runs `qpdf` on a file that exceeds the limit. [Testing](./testing.md) explains how to write both kinds of tests.
