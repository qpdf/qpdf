# Testing

This page is about which tests to write, and how to write and run them with `qtest`, qpdf's test framework. The [qtest manual](https://qtest.sourceforge.io/doc/qtest-manual.html) has the details.

If you aren't sure how to write a test, send your change anyway and tell us how to see the problem.

## Choosing a Test

Which kind of test to use is a judgment call, but usually it goes like this:

* **Run the `qpdf` command on a file.** This is the best way to test a feature or the way qpdf behaves. The test runs a command on an input file and compares the result with a file that holds the expected result. It keeps working however the code inside is arranged, and anyone can run the same command by hand. Start here, and use another kind of test only for what you can't reach this way. These tests are in `qpdf/qtest`.

* **Call the public API.** For a function that the `qpdf` command doesn't use, or for how the API itself behaves, write a function in `qpdf/test_driver.cc` that calls it and checks the result with `assert`.

* **Call the internal API.** For the building blocks inside the library, such as a parser or a filter, write a unit test in `libtests` that checks the result with `assert`. The programs there can use qpdf's private headers.

You'll also see tests in other styles, because qpdf's tests were written over many years. Many of the older test programs print messages, and the test compares them with a file of expected output. In new test code, use `assert` instead.

There are also tests of the example programs in `examples/qtest`, and tests of the fuzzers in `fuzz/qtest`.

Whenever you can, add to a test file that exists. Look for one about the same feature, such as `linearization.test`, before you create a file.

## Writing Good Tests

* A test should fail without your change. If you fixed a bug, run the test on the old code to make sure that it catches the bug.

* Check outcomes and not steps. A good test still passes after someone rearranges the code without changing what it does. A test that follows the code line by line breaks whenever the code changes, and it doesn't find mistakes. It locks them in.

* Work out the expected result yourself. Don't copy what the program printed until you've checked that it's right, and don't calculate it in the test the same way the code does, because that shows only that the code agrees with itself. If the test creates a PDF file, you may not be able to do this completely. In that case, decide up front exactly what to look for in the file, or otherwise make sure that it has the intended properties.

* Keep tests simple. A helper function that removes repetition is fine, but if a test needs a lot of machinery, look for another way to test the same thing. Use the smallest input file that shows the problem.

* Code that other tests already run usually doesn't need a unit test of its own. A unit test of trivial code can even do harm. If nothing else uses the code anymore, the unit test hides that, because the code still counts as covered. A unit test of a tricky case is worth writing even if other tests run the same code. Say in a comment why it's there.

* Use a comment for what the test can't show by itself, such as why it exists or what it deliberately leaves out. Don't describe what each line does.

* If you had to guess what the right behavior is, say so in the pull request.

* If your change makes an existing test fail, stop and work out why. The test may be wrong, but the failure may also show that the change is. If the new result is right, update the expected result and explain it in the pull request.

## Coverage

Test every reasonable path through new code. C++ leaves many mistakes to be found when the program runs, so code that no test runs may well be broken. But don't contrive cases to test internal errors or conditions that are very hard to reach. Codecov shows what each pull request leaves uncovered, and you can [create a report yourself](./building.md#coverage). The Codecov report is there to inform you. It doesn't make the build fail.

Coverage shows that code ran, not that it did the right thing. Don't add a test only to raise the number. A test that wouldn't notice a wrong answer is worse than none, because it hides the gap.

Some code can't reasonably be tested, such as code for one unusual platform or an error that should never happen. If it's a check for something that should be impossible, use `util::internal_error_if`. If it's an error that is too hard to cause in a test, use `util::no_ci_rt_error_if`. Both are in `Util.hh`. They make it clear that the gap is intentional, and they keep it out of the coverage report, because the `throw` is in the helper and not in your code.

### QTC::TC

You'll see calls to `QTC::TC` in the code. They are from qpdf's original coverage system, which is much older than its use of Codecov. A call records that the tests reached it:

```cpp
QTC::TC("qpdf", "QPDF eof skipping spaces before xref", skipped_space ? 0 : 1);
```

The first argument names a file, here `qpdf.testcov`. The second is a case that has to be listed in that file, followed by a number:

```
QPDF eof skipping spaces before xref 1
```

The test suite fails unless the tests reach the call with every value of the third argument from 0 to that number. If there is no third argument, the number is 0. The first two arguments have to be literal strings, because `qtest` finds them by reading the source code.

A call does nothing unless certain environment variables are set, as they are when the test suite runs, so the calls don't affect people who use qpdf.

In new code, use `QTC::TC` only where Codecov can't show what you need to know:

* The call has a third argument.
* The branch has no other statement in it.

## Adding a Test

A test file is a Perl program whose name ends in `.test`. `qtest` finds the files by itself. Each file has a variable called `$n_tests`, and the run fails if the number of tests doesn't match it, so update it when you add a test, but don't update it in a way that defeats its purpose, such as by counting the tests as they run. It stands as a cross-check that no tests were skipped.

Input files and expected results go in a directory below the test file: `qpdf/qtest/qpdf` for tests of the `qpdf` command and `test_driver`, and `libtests/qtest/<program>` for a program in `libtests`.

CI runs the tests on Linux, Windows and macOS, and with sanitizers, and they have to pass everywhere. Make sure that nothing in the expected result depends on the system or changes from one run to the next, such as a time or random data.

### Running a Command

This test runs a command and checks what it prints and its exit status:

```perl
$td->runtest("check damaged file",
             {$td->COMMAND => "qpdf --check damaged.pdf"},
             {$td->FILE => "damaged-check.out", $td->EXIT_STATUS => 3},
             $td->NORMALIZE_NEWLINES);
```

By convention, the name of a file with expected output ends in `.out`. If the output is short, put it in the test with `$td->STRING => "text\n"` instead of `$td->FILE`. Always use `$td->NORMALIZE_NEWLINES` when you compare text, so that the test passes on Windows.

### Comparing PDF Files
<!-- build-scripts/test-alt-zlib, build-scripts/test-zopfli and manual/release-notes.rst refer to this section -->

To check a file that qpdf writes, call `check_pdf`, which is in `qpdf/qtest/qpdf_test_helpers.pm`:

```perl
check_pdf($td, "remove page labels",
          "qpdf --static-id --remove-page-labels in.pdf",
          "out.pdf", 0);
```

It adds `a.pdf` to the end of the command as the output file, and runs it. The command has to print nothing and exit with the status in the last argument. Then it compares `a.pdf` with the expected file, here `out.pdf`. Each call counts as two tests in `$n_tests`.

If the command prints something, such as a warning, write the two tests yourself. By convention, the one that compares the files is called "check output":

```perl
$td->runtest("duplicated dictionary keys",
             {$td->COMMAND => "qpdf --static-id dupkeys.pdf a.pdf"},
             {$td->FILE => "dupkeys.out", $td->EXIT_STATUS => 3},
             $td->NORMALIZE_NEWLINES);
$td->runtest("check output",
             {$td->COMMAND => "qpdf-test-compare a.pdf dupkeys-out.pdf"},
             {$td->FILE => "dupkeys-out.pdf", $td->EXIT_STATUS => 0});
```

Call the files that a test creates `a.pdf`, `b.pdf` and so on, because the test suite deletes files with those names when it finishes.

Tests must not depend on which version of zlib qpdf was built with, because different versions compress the same data differently. `qpdf-test-compare`, which `check_pdf` also uses, takes care of this. It compares the two files object by object, and looks at the data in compressed streams after uncompressing it. It ignores a few things that may differ: the length of a stream, the parts of `/ID` that qpdf generates, the generated fields in `/Encrypt`, and the contents of cross-reference streams. CI runs the tests with a different zlib to make sure that they pass. The script that it uses, `build-scripts/test-alt-zlib`, installs packages, so use it as an example if you want to do the same on your own system, rather than running it.

* If the files match, it prints the expected file. That is why the expected result of the `qpdf-test-compare` command above is `dupkeys-out.pdf`.
* If they don't, it prints the actual file. Once you're sure that the new result is right, you can use that output to replace the expected file.
* If you set the `QPDF_COMPARE_WHY` environment variable, it prints the first difference instead. To see all of the real differences, convert both files with `qpdf --qdf` and compare them as text.

Sometimes `qpdf-test-compare` won't do, because you're testing one of the things that it ignores. A linearized file, for example, contains the positions of its own objects. In that case, create the file with `--compress-streams=n`, so that zlib isn't involved, and compare the files directly.

Some options make qpdf write exactly the same file every time: `--static-id`, `--deterministic-id` and, for encrypted files, `--static-aes-iv`. You need them only when you compare files directly, because `qpdf-test-compare` doesn't mind the differences that they prevent. Many of the tests use them anyway. The ID that `--deterministic-id` creates depends on the contents of the file, including compressed data, so it can change with the version of zlib.

### Adding to a Test Program

`qpdf/test_driver.cc` and some of the programs in `libtests`, such as `objects.cc`, are collections of numbered functions. To add one:

1. Write a function whose number is one more than the highest one there:

   ```cpp
   static void
   test_200(QPDF& pdf, char const* arg2)
   {
       // Do something with pdf, and check it with assert.
   }
   ```

   `pdf` is the input file, already open. `arg2` is an optional argument from the command line.

2. Add `{200, test_200}` to `test_functions`, near the end of the file.

3. If the test doesn't need an input file, add its number to `ignore_filename`.

4. Run it from a `.test` file. Without an input file, use `-` in place of its name.

   ```perl
   $td->runtest("page labels API",
                {$td->COMMAND => "test_driver 200 minimal.pdf"},
                {$td->STRING => "test 200 done\n", $td->EXIT_STATUS => 0},
                $td->NORMALIZE_NEWLINES);
   ```

If nothing that exists is close to what you're testing, create a program in `libtests` and add it to `libtests/CMakeLists.txt`. Its first include has to be `<qpdf/assert_test.h>`.

## Running the Tests

[Building qpdf](./building.md#running-some-of-the-tests) shows how to run all of the tests, one suite or one file. When a test fails, the details are in `qtest.log`, in the directory of that suite inside the build directory.

You can also run a program from the build directory by hand, which is useful with a debugger:

```sh
cd qpdf/qtest/qpdf
../../../cmake-build-maintainer/qpdf/test_driver 200 minimal.pdf
```

Some tests are off by default, because they need extra software or a lot of space:

* Set `QPDF_TEST_COMPARE_IMAGES=1` to compare the pages of PDF files as images. The [installation chapter](https://qpdf.readthedocs.io/en/stable/installation.html) of the manual lists what this needs.
* Set `QPDF_LARGE_FILE_TEST_PATH` to the full path of a directory to test files larger than 4 GB. This needs about 11 GB of free space.

## Running pikepdf's Tests

pikepdf is a Python library that is built on qpdf, and its tests are good at finding changes that would break programs that use the library. CI runs them. To run them yourself, use a separate shell, because this changes the environment. Start at the top of the qpdf source tree, after building qpdf with the `maintainer` preset:

```sh
export QPDF_SOURCE_TREE=$PWD
export QPDF_BUILD_LIBDIR=$QPDF_SOURCE_TREE/cmake-build-maintainer/libqpdf
export LD_LIBRARY_PATH=$QPDF_BUILD_LIBDIR
cd "$(mktemp -d)"
python3 -m venv v
. v/bin/activate
git clone https://github.com/pikepdf/pikepdf
cd pikepdf
python3 -m pip install --upgrade pip
python3 -m pip install . --group test
pytest -n auto
```

If something fails, `git bisect` can find the change to qpdf that caused it. Use a separate clone of qpdf, and build and install again at each step, because pikepdf is compiled against qpdf's headers:

```sh
cmake --build "$QPDF_SOURCE_TREE/cmake-build-maintainer" --target libqpdf
git clean -dfx
python3 -m pip install --force-reinstall --no-deps .
pytest -n auto
```
