# Handling Security Reports

This file is for qpdf maintainers, and for AI working for a maintainer. It says how security reports are handled: what goes in commits, release notes and advisories, and when. It doesn't prescribe a working procedure; each maintainer has their own. What reporters and packagers can expect is in [SECURITY.md](./SECURITY.md), which also says what counts as a vulnerability.

Reports arrive as GitHub repository security advisories, each identified by a GHSA ID such as GHSA-3v42-h8mj-8q3h. Every change to an advisory, including accepting, closing, editing, requesting a CVE, crediting, commenting and publishing, is outward-facing. AI may draft such changes but makes none of them without the maintainer's go-ahead.

## Openness

Only an advisory's publication waits for the release. Fixes are developed on public branches so CI runs on them, and the GHSA ID appears in the fixing commit, its release-note bullet and its test file names before the advisory is published. Anyone without access to the advisory can tell that such a commit fixes a security bug but not much more. Most qpdf reports are crashes or excessive CPU or memory use caused by crafted input, the kind of bug fuzzers find routinely, so revealing early that a commit is a security fix costs little, and a fix made for a report can always be found by its ID.

For a bug that looks exploitable beyond a crash, such as a controllable heap overflow, consider developing the fix in the advisory's temporary private fork and pushing it on release day instead.

## Triage

- When triage confirms a bug that we'll fix, accept the advisory (move it from triage to draft) and correct its metadata: ecosystem `other`, package `qpdf`, and the affected range as the analysis found it, which is often not what the reporter claimed.

- Keep one advisory per bug, usually the earliest or most complete report. Close the others as duplicates, credit their reporters on the one kept, and fold anything they add, such as another entry point or a better analysis, into its description.

- A report of a bug already fixed in a release, but never identified as a security fix, is accepted and published like any other, naming the release that fixed it. Its commit doesn't name the advisory, so the advisory's Fix section is the only link between them. A report of a bug fixed on main but not yet released is a duplicate of whatever advisory that fix names, or is accepted if there is none.

- Close a report that isn't a vulnerability as defined in SECURITY.md, saying why. The reporter is free to reopen it as a regular issue.

- Rescore every accepted advisory with our own CVSS 3.1 vector and a one-line justification, and say in the advisory when it differs from the reporter's. AI does the scoring and the maintainer approves it: there are too many AI-found reports to score by hand.

- Request a CVE through GitHub for each accepted advisory when it's accepted. This is best effort: if a request produces nothing, don't follow up, since a fix matters far more than its CVE. Other CVE Numbering Authorities sometimes assign CVEs to published qpdf advisories without asking; VulnCheck assigned CVE-2026-147285 to GHSA-248r-xqc3-9538. When a CVE appears, add it to the release notes and, where GitHub allows, to the advisory.

## Fixes

- A security fix is one commit containing only the fix, its tests and its release-note bullet, so a packager can cherry-pick it onto an earlier release. Its title ends with `(fixes GHSA-…)`, or `(fixes GHSA-…, GHSA-…)` when it fixes several advisories, and it names the CVE too when there is one. When duplicates were closed, the commit message names their IDs as well, so searching the history for any of them finds the fix. Preparatory refactoring and defense in depth that a packager doesn't need go in separate commits.

- Look for variants of the reported path, not only the reporter's input, and fix the bug they share.

- When crafted input causes unbounded recursion or work through a structure the PDF specification forbids, prefer rejecting that structure (a warning, with the offending object treated as null) over limiting depth or adding loop detection. A depth limit is a reasonable backstop. Malformed input should produce warnings and exit status 3, not a crash or a hard error, unless qpdf really can't continue.

- Write test inputs from scratch, as small as will show the fix in effect, rather than using the reporter's files; a short chain that triggers the new warning is enough, without reproducing the original crash at full size. Name them after the advisory's first ID block, as in `issue-3v42a.pdf`, and add them to the fuzz corpus. Don't use a reporter's trigger as a test if another fix in the same series keeps it from reaching the code its own fix changes.

## Release Notes

- Each security fix has its own bullet under "Bug fixes" for the next release. It describes the effect users see, says which release introduced the bug if that's known, and ends with "This fixes a security vulnerability (GHSA-…)." or, for several advisories, "This fixes security vulnerabilities (GHSA-…, GHSA-…)." It names the CVE too when there is one.

- Release notes don't contain commit hashes. The advisory names the commit.

- A later fix for the same advisory, before the release, rewrites the existing bullet rather than adding another. A security fix identified only after its release is noted in that release's bullet.

## The Advisory

- Accept the advisory when triage confirms the bug (see "Triage").

- Once the fix is on main, add a "Fix" section to the advisory's description, before the proof of concept: "Fixed in qpdf X by commit <full hash> (<commit title>). <What the fix does.> Notes for packagers: the fix is that single commit, which can be backported to earlier versions. Its code changes apply cleanly to <versions>; conflicts are limited to release notes and the test suite." Check the backport claim by cherry-picking the commit onto earlier release tags. Correct the reporter's description where the analysis found otherwise, such as the root cause or the affected versions.

- Right after the release that contains the fix is out, set the patched version and publish the advisory.

- Comment to the reporter when triage concludes (confirmed, duplicate, already fixed, or not a vulnerability, and why), when the fix is on main (naming the commit), and when the advisory is published.

## At Release

When a release is prepared, every advisory fixed since the previous release has its release-note bullet, with its CVE if it has one, and its advisory has its Fix section and a correct affected range. After the release is out, each such advisory has its patched version set, is published, and its reporter has been told.
