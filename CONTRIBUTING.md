# Contributing

**Contributions are very welcome**: results from other boards, bug fixes, drivers, documentation, questions that show where the
documentation fails. This is a research project, so answers may take a while.

## Rules

1. **Pull requests only.** Nobody pushes to `main` directly. Fork the repository, make a branch, and open a pull request. Every
   change is reviewed before it is merged, and may be declined.
2. **Only submit what you have the right to submit.** Keep the original authors' names and licence notices on code that is not yours,
   and say where it came from.
3. **Respect the licences.** Your contribution is under the licence of the part it changes, see
   [docs/licensing.md](docs/licensing.md). No ESP-IDF code in the kernel patches, no GPL code in `loader/`.
4. **No binaries, firmware dumps, vendor SDK files, passwords or keys.**
5. **Be honest about testing.** Say what you ran and on which board. "Not tested" is a fine answer, an invented result is not.
6. **Be decent to people.** No harassment, insults or spam.
7. **Report vulnerabilities privately**, as [SECURITY.md](SECURITY.md) describes, and accept its terms: no warranty, no liability.

**Whoever does not comply with these rules will not be allowed to contribute or take part in this project again.** The maintainer
decides.

## How to

1. For anything large, open an issue first, so that no work is wasted.
2. Keep each pull request to one subject, and explain why the change is needed.
3. Run the tests in [docs/testing.md](docs/testing.md) that apply, and put the results in the pull request.
4. Kernel changes: edit `src/linux-7.4` and add the change as a further file in `patches/linux/`. Follow the kernel's coding style
   and put an SPDX line in new files. What is not specific to this project belongs upstream.

**Results from another board** are especially useful. Include the exact module, its flash and PSRAM size, and the output of
`tools/bootlog.py` and `tools/soak.py`. Check logs for private data first.

Until the licence for the project's own files is decided (see [docs/licensing.md](docs/licensing.md)), pull requests to those files
may have to wait.
