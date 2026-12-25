# Handling Security Reports

Note: when changing this file, see also .oss-scanner/threat_model.md and .oss-scanner/report_guidelines.md.

This file is for qpdf maintainers. It says how security reports are handled: what goes in commits, release notes and advisories, and when. It doesn't prescribe a working procedure; each maintainer has their own. AI working for a maintainer follows these rules just as a person does. What reporters and packagers can expect is in [SECURITY.md](./SECURITY.md), which also says what counts as a vulnerability.

A security bug comes to us as a GitHub repository security advisory, identified by a GHSA ID such as GHSA-3v42-h8mj-8q3h, as a regular issue, or as both. When one is reported by email, the maintainer asks the reporter to file an advisory, or files one, unless there's a compelling reason not to. A regular issue gets an advisory only when the maintainer judges that the bug warrants one, and the maintainer may convert the issue to an advisory for it. Throughout qpdf's history, security bugs have been fixed through the regular issue workflow, and most still are. An advisory adds triage, scoring, a CVE request and a coordinated publication; that work is worth its cost for a serious bug, but maintainer time and attention are scarce, and for most crafted-input bugs they are better spent on the fix.

Every security fix follows "Fixes". A bug with an advisory also follows "Advisories".

## Fixes

- A security fix is one commit if at all possible, containing only the fix, its tests and its release-note bullet, and ideally nothing, such as a new API, that would require a minor version bump. A packager can then cherry-pick it onto an earlier release. Preparatory refactoring and defense in depth that a packager doesn't need go in separate commits. For a regular issue, the commit title ends with `(fixes #nnnn)` and the release-note bullet is an ordinary bug fix, as for any other bug.

- Look for variants of the reported path, not only the reporter's input, and fix the bug they share. Those may be in the same commit as the security fix if any backporter would also want them. Otherwise, they may be committed separately.

- qpdf reads PDF as it is found in the wild, not only as the PDF specification allows. It must never reject a file that has a sensible interpretation, even one that violates the specification, and any change that makes previously accepted input invalid needs scrutiny, because qpdf takes compatibility seriously. Some constructs, though, no reader could interpret, such as an object stream stored in another object stream, and a file containing one can only be crafted or broken. When crafted input causes unbounded recursion or work through such a construct, prefer rejecting the construct (a warning, with the offending object treated as null) over limiting depth or adding loop detection. A depth limit is a reasonable backstop. A fix that turns what would certainly have been a crash into an error is appropriate. Malformed input should produce warnings, not a crash or a hard error, unless qpdf really can't continue.

- A reporter's file is often a good test input; fuzzer output in particular is usually minimized already. When the file is large, uses a lot of CPU or memory, or carries material the test doesn't need, write a smaller input from scratch, just large enough to show the fix in effect: a short chain that triggers the new warning is enough, without reproducing the original crash at full size. Don't use a reporter's trigger as a test if another fix in the same series keeps it from reaching the code its own fix changes.

## Advisories

### Openness

Only an advisory's publication waits for the release. Fixes are developed on public branches so CI runs on them, and the GHSA ID appears in the fixing commit, its release-note bullet and its test file names before the advisory is published. Anyone without access to the advisory can tell that such a commit fixes a security bug but not much more. Most qpdf reports are crashes or excessive CPU or memory use caused by crafted input, the kind of bug fuzzers find routinely, so revealing early that a commit is a security fix costs little, and a fix made for a report can always be found by its ID.

For a bug that looks exploitable beyond a crash, such as a controllable heap overflow, consider developing the fix in the advisory's temporary private fork and pushing it on release day instead.

### Triage

- Before working on an advisory, read its comments, and check whether it has a temporary private fork. If it does, list the fork's pull requests: a reporter may propose a fix there, and nothing in the advisory or its comments says so. GitHub doesn't allow comments in the fork, so respond to such a pull request in the advisory's comments.

  ```
  gh api repos/qpdf/qpdf/security-advisories/<GHSA-ID>/comments
  gh api repos/qpdf/qpdf/security-advisories/<GHSA-ID> --jq '.private_fork.full_name'
  gh pr list --repo <fork> --state all
  ```

- When triage confirms a bug that we'll fix, accept the advisory (move it from triage to draft) and correct its metadata: ecosystem `other`, package `qpdf`, and the affected range as the analysis found it, which is often not what the reporter claimed.

- Keep one advisory per bug, usually the earliest or most complete report. Close the others as duplicates, credit their reporters on the one kept, and fold anything they add, such as another entry point or a better analysis, into its description.

- When a bug has both a regular issue and an advisory, whether filed separately or by converting the issue, keep the advisory and treat the issue as a duplicate. Close the issue with a comment that the bug is being handled through a different workflow, without repeating anything from the advisory, and credit the issue's author on the advisory.

- A report of a bug already fixed in a release, but never identified as a security fix, is accepted and published like any other, naming the release that fixed it. Its commit doesn't name the advisory, so the advisory's Fix section is the only link between them. A report of a bug fixed on main but not yet released is a duplicate of whatever advisory that fix names, or is accepted if there is none.

- Close a report that isn't a vulnerability as defined in SECURITY.md, saying why. The reporter is free to reopen it as a regular issue.

### Scoring and CVEs

- Rescore every accepted advisory with our own CVSS 3.1 vector and a one-line justification, and say in the advisory when it differs from the reporter's. The maintainer may delegate the scoring to AI. Score a library bug for the reasonable worst case, a service that processes untrusted files unattended: a crafted-file bug is `AV:N/AC:L/PR:N/UI:N`. A documented setting that the bug needs, such as recovery disabled or a particular crypto provider, doesn't raise the attack complexity.

- If requested by the reporter, request a CVE through GitHub for each accepted advisory when it's accepted. This is best effort: if a request produces nothing, don't follow up, since a fix matters far more than its CVE. Other CVE Numbering Authorities sometimes assign CVEs to published qpdf advisories without asking; VulnCheck assigned CVE-2026-147285 to GHSA-248r-xqc3-9538. When a CVE appears, add it to the release notes and, where GitHub allows, to the advisory. Experience shows low correlation, in either direction, between requesting a CVE and getting one.

### Commits, Tests and Release Notes

- The fix's commit title ends with `(fixes GHSA-…)`, or `(fixes GHSA-…, GHSA-…)` when it fixes several advisories, and it names the CVE too when there is one. When duplicates were closed, the commit message names their IDs as well, so searching the history for any of them finds the fix.

- Test files are named after the advisory's first ID block, as in `issue-3v42a.pdf`.

- Each fix has its own bullet under "Bug fixes" for the next release. It describes the effect users see, says which release introduced the bug if that's known, and ends with "This fixes a security vulnerability (GHSA-…)." or, for several advisories, "This fixes security vulnerabilities (GHSA-…, GHSA-…)." It names the CVE too when there is one.

- Release notes don't contain commit hashes. The advisory names the commit.

- A later fix for the same advisory, before the release, rewrites the existing bullet rather than adding another.

- If a previously fixed bug gets an advisory after the fix has already been released and that advisory is accepted, you may edit the prior release's release notes to include the advisory's GHSA ID to make it easier for a reader to determine where the bug was fixed. This also applies for CVEs that are assigned later.

### The Fix Section and Comments

- Once the fix is on main, add a "Fix" section to the advisory's description, before the proof of concept: "Fixed by commit <full hash> (<commit title>). The fix will be in the next qpdf release, expected soon; its version will be added here at that time. <What the fix does.> Notes for packagers: the fix is that single commit, which can be backported to earlier versions. Its code changes apply cleanly to <versions>; conflicts are limited to release notes and the test suite." Check the backport claim by cherry-picking the commit onto earlier release tags. Correct the reporter's description where the analysis found otherwise, such as the root cause or the affected versions.

- Wait until after the release that contains the fix is out to publish using the procedure in [After Release](#after-release).

- Comment to the reporter when triage concludes (confirmed, duplicate, already fixed, or not a vulnerability, and why), when the fix is on main (naming the commit), and just before the advisory is published.

### Release Preparation

When a release is prepared, first re-read every advisory we have treated as done: fixed on main, closed, or published since the previous release. Look for comments, and changes to the description, made after we last acted on it. Reporters often add information after a fix, and a fix can turn out to be incomplete. An advisory with such news isn't done. Resolve the news before the release, or hold that advisory back from publication and bring it to the maintainer. A published advisory whose fix turns out to be incomplete also goes to the maintainer.

To find those advisories, list them all:

```
gh api --paginate 'repos/qpdf/qpdf/security-advisories?per_page=100'
```

The ones treated as done are those in state `draft` whose description has a Fix section, and those whose `closed_at` or `published_at` is later than the previous release's tag. Read each one's comments with `gh api repos/qpdf/qpdf/security-advisories/<GHSA-ID>/comments`: a comment by anyone else after our last one is news. The API keeps no history of the description, so when `updated_at` is later than our last comment, read the description for anything added since the Fix section was written. If an advisory has a temporary private fork, list its pull requests too, as in [Triage](#triage): a pull request opened after we last acted is news.

Then every advisory fixed since the previous release has its release-note bullet, with its CVE if it has one, and its advisory has its Fix section and a correct affected range. These are the advisories in state `draft` with a Fix section. Check that each has a bullet in the next release's section of `manual/release-notes.rst`, and that each GHSA ID in that section belongs to one of them. Check whether GitHub has assigned a CVE with

```
gh api repos/qpdf/qpdf/security-advisories/<GHSA-ID> --jq .cve_id
```

Also search https://www.cve.org for qpdf: other CVE Numbering Authorities sometimes assign one without telling us. If one has been assigned, add it to the advisory's release-note bullet.

### After Release

When the release is out, for each advisory fixed in it:

- In its Fix section, replace "The fix will be in the next qpdf release, expected soon; its version will be added here at that time." with "The fix is in qpdf <version>." Save the edited description to a file and upload it:

  ```
  gh api -X PATCH repos/qpdf/qpdf/security-advisories/<GHSA-ID> -F description=@<file>
  ```

  GitHub may answer with an HTTP 500 error even though it saved the description, so read the description back to see whether it took.

- Set its patched version to the release's version:

  ```
  gh api repos/qpdf/qpdf/security-advisories/<GHSA-ID> \
      --jq '{vulnerabilities: .vulnerabilities | map(.patched_versions = "<version>")}' |
    gh api -X PATCH repos/qpdf/qpdf/security-advisories/<GHSA-ID> --input -
  ```

- If it has a temporary private fork, close any open pull request there. GitHub won't publish an advisory while one is open, and it doesn't allow comments in the fork, so say anything the pull request's author should hear in the comment to the reporter:

  ```
  gh api repos/qpdf/qpdf/security-advisories/<GHSA-ID> --jq '.private_fork.full_name'
  gh pr list --repo <fork>
  gh api -X PATCH repos/<fork>/pulls/<number> -f state=closed
  ```

- Tell its reporter that it is being published and which release has the fix. Do this before publishing, since GitHub closes an advisory's comments when it is published:

  ```
  gh api repos/qpdf/qpdf/security-advisories/<GHSA-ID>/comments -f body=<comment>
  ```

- Publish it:

  ```
  gh api -X PATCH repos/qpdf/qpdf/security-advisories/<GHSA-ID> -f state=published
  ```
