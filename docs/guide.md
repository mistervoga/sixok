# Guide

## 1. First start

```sh
sixok mail
```

The first time, sixok asks for the **password** of your mail account. Gmail requires an [app password](https://myaccount.google.com/apppasswords), which needs 2-Step Verification. The input stays hidden. sixok verifies the password on the server and stores it encrypted.

After that, your newest messages appear. `sixok` on its own shows all commands.

GnuPG may ask for the passphrase of your OpenPGP key. That is not your mail password.

**Needed in Thunderbird:** at least one OpenPGP key, under **Account Settings → End-To-End Encryption**. If the private key is missing from GnuPG, sixok asks for a backup file. Export it with **Tools → OpenPGP Key Manager → File → Backup Secret Key(s) To File**.

## 2. List messages

```sh
sixok mail            # the newest 10
sixok mail -u         # unread only
sixok mail -n 50      # more of them
```

Each line shows date, sender and subject. Listing never marks anything as read. Use Thunderbird to open a message.

## 3. Send a message

```sh
sixok mail send
```

1. Enter the recipient address and the subject.
2. Vim opens. Just start typing.
3. Done: **Esc**, then `:wq` and **Enter**. Cancel: **Esc**, then `:cq` and **Enter**. The status line shows both.
4. Confirm with `y`.

Your Thunderbird signature is added automatically.

You can also pass the details directly:

```sh
sixok mail send -s "Report" -a report.pdf user@example.org
```

To use another editor: `export EDITOR=nano`. Without Vim and `EDITOR`, sixok reads line by line until Ctrl+D.

## 4. Switch accounts

```sh
sixok account
```

```text
* 1  test@example.net
  2  second@example.org
Account number (Enter = keep *): 2
Active account: second@example.org
```

Your choice is remembered. `sixok account 2` switches directly.

For a single call:

```sh
sixok mail -A 2       # account 2
sixok mail -A         # choose from the list
```

Every account has its own password; sixok asks for it on first use. Accounts without an OpenPGP key can list messages, and send them unsigned after you confirm.

## 5. Change the password

```sh
sixok account password
```

## 6. Send encrypted mail

Set up the public key of the recipient once:

```sh
gpg --import key.asc
gpg --fingerprint user@example.org        # compare it with the recipient
gpg --quick-lsign-key FINGERPRINT         # only after comparing
```

Then:

```sh
sixok mail send -e user@example.org
```

If a key is missing, nothing is sent. Subject and addresses always stay readable.

## 7. Send from scripts

```sh
sixok mail send -s "Backup finished" user@example.org < report.txt
```

If the text comes from a file or pipe, the message is sent **without confirmation**. Subject and address are required in that case. The password must have been stored once from a terminal.
