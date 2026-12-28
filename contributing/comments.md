# Comments

This page is about comments for people who work on qpdf's code. The `///` comments on classes and functions are for people who call them, so they describe what the code does, even if that is clear from reading it.

## When to Write a Comment

Write a comment when a careful person who reads only the code would probably misjudge it. They might take it for a mistake, or change it in a way that breaks something. The comment tells them what they need to know. For example, without this comment, someone might well "improve" the code below it:

```cpp
// Do not canonicalize the file name. Using two different paths to refer to the same file is a
// documented workaround for duplicating a page.
```

If you can't say what someone would get wrong, leave the comment out. Every comment is one more thing to read and to keep correct, and nothing fails when it's wrong.

## What to Write

* Describe the code as it is, not how it got that way. Most readers never saw the old version. Words like "now", "instead", "no longer" and "anymore" often mean that a comment is about the change and not about the code. The reason for a change goes in the commit message, and in the release notes if people would want to know. History belongs in a comment only when it explains today's code, such as code that is there to stay compatible with an old version.

* Keep it short. Say what the reader needs at that spot, and stop. Don't repeat what the manual, the header file or a nearby comment says, because the copies stop agreeing over time.

* Don't repeat a value that is in the code, such as the value of a constant. Use its name, or leave it out. If someone changes `sleep(10)` to `sleep(20)`, a comment that says "wait 10 seconds" becomes wrong, and nobody notices.

* Don't say how many items a list has or how many points you're about to make. This applies to documentation too. The number adds nothing, and when someone adds or removes an item, it becomes wrong and nobody notices. Write "It does the following things:" and not "It does these three things:".

* Start by naming what the comment is about. "Long enough that a chance match is negligible" makes the reader work out what is long enough. "Pick a key long enough that a chance match is negligible" doesn't.

## Referring to Something Else

These rules apply to documentation as well as to comments.

* If you refer to a comment, or to a section of a document, put a comment there that points back. Otherwise, someone will move or rename it without knowing that anything depends on it. You don't need this if something would fail when the reference breaks, such as the build or a test.

  In a Markdown file, put the comment right below the heading:

  ```markdown
  ## Coverage
  <!-- testing.md links to this section -->
  ```

  In the manual, use `.. CONTRIBUTING.md links to this section.` If many places refer to the same one, say what to search for rather than listing them all.

* Keep each fact in one place, and refer to it from the others. If you can't avoid a second copy, put a comment at each one that names the other, and say which one is right if they disagree.

* Don't refer to something that the reader can't see, such as your own notes or a conversation with an AI tool. Put what matters in the comment.

* Don't refer to a commit by its hash, because hashes change when commits are rebased. If the commit is already on qpdf's main branch, you can give its title and date. The number of an issue or a pull request is fine, because it doesn't change.

## TODO Comments

* Remove a TODO comment only if you have done what it says. It may be the only record that something is unfinished.

* If it takes more than one line, indent the other lines by one extra space, so that editors highlight all of it:

  ```cpp
  // TODO: This is a
  //  multi-line TODO.
  ```
