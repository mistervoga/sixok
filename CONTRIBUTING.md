# Contributing

Bug reports, ideas and pull requests are welcome.

## Report a bug

Open an issue with:

- the command you ran and the complete error message
- the output of `sixok -V`, `curl --version` and `gpg --version`
- your distribution and how Thunderbird is installed (package, Snap or Flatpak)

**Remove passwords, mail addresses and message contents first.** Never post your `prefs.js`.

Do not describe security problems in a public issue. Open an issue that only asks for a private contact.

## Change the code

1. Fork the repository and create a branch.
2. Install the build dependencies from the [README](README.md), plus `python3` and `openssl` for the tests.
3. Make your change. For larger ones, open an issue first.
4. Run the tests:

   ```sh
   make test
   make clean && make CC="cc -fsanitize=address,undefined" test
   ```

5. Open a pull request that explains what changes and why.

The tests use throwaway keys and a local mail server. They never touch a real account.

## Guidelines

- C17, no compiler warnings, no new dependencies without a good reason.
- Describe every function in a comment: public ones in the header, internal ones in the `.c` file.
- Add a test for every bug fix and every new behavior.
- Update `--help`, `man/sixok.1` and `docs/reference.md` together. `make test` checks that they match.
- See [Development](docs/development.md) for the structure and the rules for passwords and untrusted text.

## Commit messages

- Subject in the imperative, at most 50 characters, without a prefix or a period: `Fix date parsing for two-digit days`
- Blank line, then what changed and why, wrapped at 72 characters.

## License

By contributing, you agree that your work is licensed under the [Apache License 2.0](LICENSE).
