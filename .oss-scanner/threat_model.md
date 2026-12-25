# Threat model

This is a summary, for the scanner, of the policy in `SECURITY.md` and `README-security.md` at the top of the repository. If they disagree, those files are right.

## What this project does and where untrusted input enters

qpdf is a C++ library, libqpdf, and a command-line tool, `qpdf`, that read, inspect, transform and write PDF files. All input files are untrusted. The case we design for is a service that processes untrusted files unattended, using either the library or the command-line tool.

The command line, the environment and the code calling libqpdf are trusted.

## What counts as a vulnerability

A vulnerability is a bug that lets a crafted input file make qpdf or libqpdf do any of the following:

- crash
- corrupt memory
- hang
- use CPU or memory far out of proportion to the file's size

That holds with default settings and with any documented command-line option or API setting, such as turning off recovery of damaged files, apart from the exceptions under "Anything to leave alone".

Issues involving the local file system are judged case by case, so report them.

If you aren't sure whether something is a vulnerability, report it.

## Components that matter most / least

- libqpdf, in `libqpdf/` and `include/`, matters most, and the `qpdf` command-line tool, in `qpdf/qpdf.cc`, is equally in scope.
- The fuzzers, examples, test programs and build scripts are not part of what we protect. They are useful for reaching libqpdf, and a libqpdf bug found through one of them is in scope.

## How to exercise it

- The image has a debug build in `/src/cmake-build-debug`. The command-line tool is `qpdf/qpdf` in that directory.
- For a build with AddressSanitizer and UndefinedBehaviorSanitizer, configure with `cmake --preset sanitizers -DBUILD_DOC=OFF` and build in `cmake-build-sanitizers`. This works without a network. It also includes the native crypto provider, which the debug build doesn't.
- `qpdf/qtest/qpdf/` has a large collection of PDF files, including inputs for bugs that have been fixed. Files named after the first block of a GHSA ID, such as `issue-3v42a.pdf`, are for past advisories.
- `fuzz/` has the fuzzers and their seed files. The build links them with a driver that runs each file named on the command line through the fuzzer.
- When you find a bug, look for other paths to the same faulty code, and for the same mistake elsewhere.

## How you rate severity

Use CVSS 3.1, and score for the reasonable worst case, a service that processes untrusted files unattended. A bug triggered by a crafted file is `AV:N/AC:L/PR:N/UI:N`. A documented setting that the bug needs, such as recovery disabled or a particular crypto provider, doesn't raise the attack complexity.

- Critical: memory corruption, or use of freed memory, where the file controls the memory involved. Example: `C:H/I:H/A:H` (9.8).
- High: other memory corruption or use of freed memory, where such control isn't shown. Example: `C:L/I:L/A:H` (8.6).
- High: a crash, a hang, or CPU or memory use far out of proportion to the file's size, with no effect on confidentiality or integrity. This is `C:N/I:N/A:H` (7.5).
- Local file system issues: score each from its own attack vector and the privileges it needs.

## Anything to leave alone

- Bugs that require the attacker to control qpdf's command line, its environment or the code calling libqpdf.
- Bugs that can be reproduced only by raising or disabling qpdf's global limits, as with `--no-default-limits`. The limits exist to protect against such files.
- Decompression bombs: the time or memory needed just to decompress stream data that expands to a very large size.
- Warnings, errors and nonzero exit statuses for damaged or malformed files. Reporting a problem and exiting cleanly is correct behavior.
- Accepting files that violate the PDF specification. qpdf deliberately reads any file that has a sensible interpretation.
