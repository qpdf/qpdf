# Command-Line Options
<!-- Many files refer to this page. Search for "contributing/command-line-options.md". -->

This page is about adding an option to the `qpdf` command. If a maintainer hasn't agreed to the option yet, please open an issue first. Once an option is released, we can't take it back or rename it without breaking people's scripts.

The `qpdf` command does its work through a public class called `QPDFJob`. When you add an option, you also add a function to one of that class's `Config` classes and a key to the JSON job file, so that people can do the same thing from a program or a file. All of these have to agree with each other and with the manual. A script called `generate_auto_job` takes care of that. It reads `job.yml` and `manual/cli.rst`, writes most of the code, and stops with an error message if you've left something out.

For more background, "[QPDFJob Design](https://qpdf.readthedocs.io/en/stable/qpdf-job.html#qpdfjob-design)" in the manual explains why it works this way, and the comments at the top of `generate_auto_job` explain how.

## Adding an Option

1. Add the option to the `options` section of `job.yml`. Most options go in the table called `main`. The list that you put it in says what kind of option it is:

   * `bare`: has no parameter, like `--qdf`
   * `required_parameter`: always has a parameter, like `--password=secret`. The value in `job.yml` is a word that describes the parameter in messages.
   * `file_parameter`: is like `required_parameter`, but shells complete the names of files
   * `optional_parameter`: may have a parameter, like `--collate` or `--collate=2`
   * `required_choices` and `optional_choices`: take one of a fixed set of values. Add the values to the `choices` section at the top of the file.

2. Add the option to the `json` section, near options that do similar things. If it makes no sense in a job file, put two underscores in front of its name. This shows that you didn't forget it.

3. Document the option in `manual/cli.rst`, in the section that fits it best:

   ```rst
   .. qpdf:option:: --remove-info

      .. help: remove file information

         Exclude file information (except modification date) from the output file.

      Exclude file information (except modification date) from the output file by
      omitting all entries (except ``/ModDate``) from the ``/Info`` dictionary in
      the document trailer.
   ```

   The part under `.. help:` is what `qpdf --help=--remove-info` shows. The rest appears only in the manual. The comment at the top of `cli.rst` has more details.

4. Run `./generate_auto_job --generate`. If you build with the `maintainer` preset, the build does this for you. Commit all of the files that it changes.

5. Implement the function that the script has declared. It has the name of the option in camel case, and it goes in `libqpdf/QPDFJob_config.cc`. Usually, it only stores a value, and the code in `QPDFJob.cc` that does the work looks at that value later:

   ```cpp
   QPDFJob::Config*
   QPDFJob::Config::removeInfo()
   {
       o.m->remove_info = true;
       return this;
   }
   ```

   Add the variable to `QPDFJob::Members` in `libqpdf/qpdf/QPDFJob_private.hh`. If you forget the function, `qpdf` doesn't link.

   **If the parameter is optional, write another function without a parameter.** The script declares it too, but nothing in qpdf calls it, so nothing tells you if you forget. Other people's programs that call it won't link.

6. Add a test that runs `qpdf` with the option and checks the result, as described in [Testing](./testing.md), and describe the option in the release notes.

## Checking Your Work

Try these, with your option in place of `--new-option`:

* `qpdf --new-option in.pdf out.pdf` does what it should.
* `qpdf --help=--new-option` shows the help, and `qpdf --help=topic` lists the option, where `topic` is the one that it belongs to.
* `qpdf --job-json-help` shows the new key, and a job file that uses it works with `qpdf --job-json-file=job.json`.
* The option is in the manual, and in the manual's index of command-line options.

## Changing an Option

You can give an optional parameter to an option that has none, or add a choice, without breaking anything for people who already use the option. That's why the script declares a function without a parameter as well: old programs still call it. Don't take away a parameter or a choice, and don't make an optional parameter required.

## Options That Need Their Own Code

For most options, the generated code only has to call the function in `Config`. If yours has to do something else on the command line, such as starting a new table, add it to the `manual` list of its table in `job.yml` as well. You then have to implement a handler in `libqpdf/QPDFJob_argv.cc` and one in `libqpdf/QPDFJob_json.cc`. The script declares both. Keep them consistent with each other, and test the option both ways, because nothing checks that they do the same thing.

## Adding an Option Table

Some options, such as `--pages`, start a group of arguments that ends with `--`. The arguments in the group have a table of their own in `job.yml`. Adding one takes more work, and we rarely do it.

The best guide is the code for `--set-page-labels`, which is a simple example. Look for these commits from January 5, 2024: "Wiring for --set-page-labels: manual (non-bisectable commit)" has what was written by hand, and "Automated changes for --set-page-labels" has what the script generated. They are separate only to make them useful as an example, so put yours in one commit.

A few things are easy to miss:

* The option that starts the table needs a handler in `QPDFJob_argv.cc`, and the handler has to call `selectOptionTable`.
* The table in `job.yml` needs a `triggers` key that names that option. Only shell completion uses it, so everything else works without it.
* Add a case to `qpdf/qtest/qpdf/completion-tests` to make sure that completion works for the new table.
