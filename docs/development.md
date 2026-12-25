# Development

C17 with GPGME, libxml2 and GLib. `curl` and Vim run as separate processes.

## Folders

| Folder | Purpose |
|---|---|
| `src/main.c`, `src/cli` | Entry point and help |
| `src/mail` | Commands, options, listing, sending |
| `src/account` | Read the Thunderbird profile, manage account and password |
| `src/mime` | Build messages, read headers |
| `src/pgp` | Keys, signatures, encryption |
| `src/net` | IMAP and SMTP through `curl` |
| `src/base` | Buffers, text, files, terminal |

Every function is described in the code: public ones in the header, internal ones in the `.c` file. "Caller frees" means that the caller has to call `free()`.

## Flow

`mail_main` in `src/mail/mail.c`:

1. `mail_options_parse` reads command and options.
2. `find_profile` and `read_prefs` read the Thunderbird settings.
3. `current_account`, `resolve_account` or `pick_account` selects the account, `identity_from` loads it.
4. `login` returns the verified password.
5. `mail_list` or `mail_send` does the work.

**Listing:** `STATUS` counts the messages. `UID SEARCH` works in windows from the end, because `curl` rejects response lines above 64 KiB. `fetch_headers` loads all headers over one connection.

**Sending:** recipients, keys and attachments are checked before `write_text` opens the editor. Then follow `mime_body`, `with_attachments`, `signed_mail`, optionally `encrypt_mail`, and `send_mail`.

## Rules

- Errors exit the program through `fail`. Where an error must not exit, the step runs in a child process (`accepted` in `login.c`).
- Wipe passwords with `explicit_bzero` after use.
- Print text from messages only with `print_text` or `print_cell`.

## Tests

```sh
make test    # the four files run in parallel
```

Requires Python 3, GnuPG and OpenSSL. The tests use throwaway keys and a local mail server, no real accounts.

| File | Checks |
|---|---|
| `tests/docs.py` | Every function is described; help, man page and reference list all commands and options |
| `tests/run.py` | MIME structure, character sets, command line errors |
| `tests/crypto.py` | Encryption and signatures against GnuPG |
| `tests/workflow.py` | Complete workflow with the real `curl` against `tests/mailserver.py` |

With memory checks:

```sh
make clean && make CC="cc -fsanitize=address,undefined" test
```
