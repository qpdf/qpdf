# How we would like reports written

## Layout and length

Keep the text short enough to read in a few minutes, not counting reproduction files. Use these sections, in this order:

- Summary: a clear description of the problem, in a few sentences, including what a crafted file can make qpdf do.
- Reproduction: a simple way to reproduce the bug.
- Root cause: a clear explanation of what is wrong in the code, naming the file and function.
- Severity: a CVSS 3.1 vector and score with a one-line justification.
- Affected versions.

## Reproduction

Use whatever combination of these shows the bug most simply:

- a crafted PDF file, as small as possible
- a script that creates a crafted PDF file
- C++ or other code that calls the library
- `qpdf` command lines

Show the commands you ran, what they printed, and how to build anything that has to be compiled. Trim stack traces and sanitizer output to the relevant frames.

## What every report should state

- Every option, API setting or crypto provider the bug needs, or that it happens with default settings.
- The commit that was tested, whether the latest release has the bug, and the release that introduced it if you know.
- Which kind of build was tested. `assert`, `qpdf_expect` and similar checks are active only in debug builds, so if the failure is one of those, say what happens in a release build.
- Every entry point you found that reaches the same faulty code.
- What was demonstrated and what is only inferred.

## Suggested fixes

Describe a fix or include a patch only when the fix is very obvious. Otherwise, leave both out of the report and end with the explanation of what is wrong.

## Style

- One root cause per report.
- Use plain, factual language, and don't repeat the same information in several sections.
- Make the title say which operation or component fails and how, as in "Infinite loop in linearization check when /T is at end of file".
