# Reference

## Commands

| Command | Effect |
|---|---|
| `sixok` | Help |
| `sixok mail` | List the newest messages |
| `sixok mail send [ADDRESS]...` | Write and send a message |
| `sixok account [ACCOUNT]` | Switch the active account |
| `sixok account password [ACCOUNT]` | Set a new password |

`ACCOUNT` is a number from the list or a mail address.

## Options

| Option | Applies to | Effect |
|---|---|---|
| `-u`, `--unread` | `mail` | Unread messages only |
| `-n`, `--limit COUNT` | `mail` | 1 to 100, default 10 |
| `-s`, `--subject SUBJECT` | `mail send` | Subject |
| `-a`, `--attach FILE` | `mail send` | Attachment, may be repeated |
| `-e`, `--encrypt` | `mail send` | Encrypt for the recipients and your own key |
| `-A`, `--account ACCOUNT` | all | Account for this call only; prompts for a choice if omitted |
| `-h`, `--help` | all | Help |
| `-V`, `--version` | `sixok -V` only | Version |

The account is taken from `-A`, then from `sixok account`, then from the Thunderbird default.

## Output

- Terminal: columns, cut to the window width.
- Pipe or file: `date<Tab>sender<Tab>subject`, uncut.
- Dates are in local time as `YYYY-MM-DD HH:MM`, or `?` if invalid.
- Data goes to stdout; prompts, hints and errors go to stderr.

```sh
sixok mail -u | wc -l       # unread messages shown, at most 10
sixok mail | cut -f3        # subjects only
```

## Exit status

| Status | Meaning |
|---|---|
| 0 | Success |
| 1 | Error or cancelled |
| 3 | The server rejected the login |

## Messages

| Message | What to do |
|---|---|
| Thunderbird profile not found | Start Thunderbird once |
| Unknown account | Use a number or address from the list shown |
| No OpenPGP key found | Create a key in Thunderbird |
| No password stored | Run `sixok account password` in a terminal |
| Login rejected | Run `sixok account password`; Gmail: use an app password |
| No trusted key | Import and confirm the key, see the [guide](guide.md#6-send-encrypted-mail) |
| Cannot reach the mail server | Check the network and the server settings in Thunderbird |
| The mail server timed out | When sending, check your Sent folder before trying again |
| The mail server rejected the message | Check address and size; the line above gives the reason |
| The mail server certificate is invalid | Check the system time and the server name |

## Files

| Path | Content |
|---|---|
| `~/.config/sixok/ACCOUNT.gpg` | Mail password, encrypted with your own key |
| `~/.config/sixok/account` | Address of the active account |
| `~/.thunderbird/` | Only read; Snap and Flatpak locations work too |

## Security

- Connections always use TLS with certificate verification.
- Password and message reach `curl` through anonymous memory, not through arguments or temporary files.
- The editor text is only stored in `$XDG_RUNTIME_DIR` (in memory, `/tmp` as a fallback) and deleted right away. Vim leaves no copies; other editors might.
- Control characters in received messages are removed before printing.
- Encryption never fails silently: no key, no message.

## Limits

- Linux only.
- Listing requires IMAP and covers the inbox only.
- No OAuth2.
- One password for both IMAP and SMTP.
- Messages up to 16 MiB in their final form; encoding adds about a third to attachments, about 80 percent with `-e`.
- ASCII mail addresses only.
- Your provider decides whether a copy appears in the Sent folder. Gmail does this.
