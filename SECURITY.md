# Security Policy

Note: when changing this file, see also .oss-scanner/threat_model.md and .oss-scanner/report_guidelines.md.

## Reporting a Vulnerability

Report security vulnerabilities privately using GitHub's private vulnerability reporting: open <https://github.com/qpdf/qpdf/security/advisories/new>, or select "Report a vulnerability" on the repository's Security tab. Please don't report a vulnerability in a public issue, discussion, or pull request.

If you must send email, send email to <qpdf-security@qbilt.org>.

## What Counts as a Vulnerability

A vulnerability is a bug that lets a crafted input file make qpdf or libqpdf crash, corrupt memory, hang, or use CPU or memory far out of proportion to the file's size. That holds with default settings and with any documented command-line option or API setting, such as turning off recovery of damaged files. There are two exceptions. A bug that can be reproduced only by raising or disabling qpdf's [global limits](https://qpdf.readthedocs.io/en/stable/cli.html#global-limits) is not a vulnerability, since those limits exist to protect against such files. Neither is the time or memory needed just to decompress stream data that expands to a very large size. A bug that requires the attacker to control qpdf's command line, its environment or the code calling libqpdf is not a vulnerability. Issues involving the local file system are judged case by case.

If you aren't sure, report it as a vulnerability. If we disagree, we'll close the report and say why, and you're free to open a regular issue.

## How Reports Are Handled

We develop fixes in public so our continuous integration runs on them. Before an advisory is published, its GHSA ID already appears in the commit that fixes it, in that commit's release-note entry, and in the names of its test files. Only the advisory's publication waits until the release that contains the fix is out. We keep the reporter informed through comments on the advisory.

## For Packagers

Each security fix is a single commit containing only the fix, its tests and its release-note entry, so it can be applied to earlier releases. The most reliable way to find it is the published advisory: its "Fix" section names the commit and the releases to which its code change applies cleanly. A fix made after the report names the advisory's GHSA ID, and its CVE ID when there is one, in its commit message, so `git log --grep=GHSA-xxxx-xxxx-xxxx` finds it too. A bug may already have been fixed when it was reported, though, and then the commit doesn't mention the advisory.

## Supported Versions

Only the latest release of qpdf is supported. Security fixes appear in a new release.
