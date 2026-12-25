"""Complete workflow with the real curl, the real GnuPG and a local TLS mail server."""
import os
import pathlib
import pty
import select
import signal
import shutil
import subprocess
import tempfile
from email import policy
from email.parser import BytesParser

import mailserver

ROOT = pathlib.Path(__file__).resolve().parent.parent
CLI = str(ROOT / "build/sixok")
PASSWORD = mailserver.PASSWORD
ASK_TO, ASK_SUBJECT, ASK_SEND = "with commas): ", "Subject: ", "(y/n): "
PREFS = '''user_pref("mail.accountmanager.defaultaccount", "account1");
user_pref("mail.account.account1.identities", "id1");
user_pref("mail.account.account1.server", "server1");
user_pref("mail.server.server1.type", "imap");
user_pref("mail.server.server1.hostname", "localhost");
user_pref("mail.server.server1.port", %d);
user_pref("mail.server.server1.userName", "test");
user_pref("mail.server.server1.socketType", 3);
user_pref("mail.identity.id1.useremail", "test@example.net");
user_pref("mail.identity.id1.fullName", "Test Person");
user_pref("mail.identity.id1.htmlSigText", "Viele Grüße");
user_pref("mail.identity.id1.openpgp_key_id", "%s");
user_pref("mail.account.account2.identities", "id2");
user_pref("mail.account.account2.server", "server1");
user_pref("mail.identity.id2.useremail", "nokey@example.net");
user_pref("mail.smtp.defaultserver", "smtp1");
user_pref("mail.smtpserver.smtp1.hostname", "localhost");
user_pref("mail.smtpserver.smtp1.port", %d);
user_pref("mail.smtpserver.smtp1.username", "test");
user_pref("mail.smtpserver.smtp1.try_ssl", 3);
'''


def mail(number, seen, date="Mon, 21 Dec 2026 10:00:00 +0000"):
    text = f"Date: {date}\r\nFrom: =?UTF-8?Q?J=C3=B6rg?= <j@example.org>\r\nSubject: * {number} FETCH {{99}} No. {number}\x1b[31m\r\nX-Spam: no\r\n\r\nContent"
    return [text.encode(), seen]


def plain(raw):
    return BytesParser(policy=policy.default).parsebytes(raw).get_body(preferencelist=("plain",)).get_content().replace("\r", "")


with tempfile.TemporaryDirectory(prefix="sixok-workflow-") as temp:
    d = pathlib.Path(temp)
    gnupg = d / "gnupg"
    gnupg.mkdir(mode=0o700)
    box, ports, certificate = mailserver.start(d)
    imap_port, smtp_port, imap_starttls, smtp_starttls = ports
    env = dict(os.environ, HOME=temp, GNUPGHOME=str(gnupg), CURL_CA_BUNDLE=str(certificate), TZ="Europe/Berlin", ASAN_OPTIONS="detect_leaks=0",
               VISUAL="", EDITOR=f"cp {d}/draft", XDG_RUNTIME_DIR=temp, TERM="xterm", LC_ALL="C.UTF-8")
    draft = d / "draft"  # The test editor copies this file.
    gpg = ["gpg", "--homedir", str(gnupg), "--batch", "--pinentry-mode", "loopback", "--passphrase", ""]

    def run(*args, text="", ok=0):
        p = subprocess.run([CLI, *args], input=text.encode(), capture_output=True, env=env, timeout=60)
        assert p.returncode == ok, (args, p.returncode, p.stdout, p.stderr)
        assert b"AddressSanitizer" not in p.stderr and b"runtime error" not in p.stderr, p.stderr
        return p.stdout.decode(), p.stderr.decode()

    def talk(args, dialog, ok=0, enter="\n"):
        """Real terminal: wait for each question, then answer."""
        pid, terminal = pty.fork()
        if not pid:
            os.execve(CLI, [CLI, *args], env)
        output, seen = b"", 0

        def receive():
            if not select.select([terminal], [], [], 10)[0]:
                os.kill(pid, signal.SIGKILL)
                raise AssertionError(f"{args}: no more output after:\n{output.decode(errors='replace')}")
            return os.read(terminal, 4096)

        for question, answer in dialog:
            while (at := output.find(question.encode(), seen)) < 0:
                output += receive()
            seen = at + len(question.encode())
            os.write(terminal, answer.encode() + (b"" if answer[-1:] in ("\x03", "\x04") else enter.encode()))
        try:
            while chunk := receive():
                output += chunk
        except OSError:
            pass
        assert os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1]) == ok, output.decode()
        return output.decode()

    try:
        subprocess.run([*gpg, "--quick-generate-key", "Test <test@example.net>", "ed25519", "sign", "0"], check=True, capture_output=True)
        keys = subprocess.run([*gpg, "--with-colons", "--list-keys"], check=True, capture_output=True, text=True).stdout
        fpr = next(line.split(":")[9] for line in keys.splitlines() if line.startswith("fpr:"))
        subprocess.run([*gpg, "--quick-add-key", fpr, "cv25519", "encr", "0"], check=True, capture_output=True)
        profile = d / ".var/app/org.mozilla.Thunderbird/.thunderbird/abc.default"  # Flatpak
        profile.mkdir(parents=True)
        (profile.parent / "profiles.ini").write_text("[Profile0]\nPath=abc.default\nDefault=1\n")
        (profile / "prefs.js").write_text(PREFS % (imap_port, fpr, smtp_port))
        stored = d / ".config/sixok/test@example.net.gpg"

        # First start: wrong password, right password, typo, cancel.
        text = "Hello\n.\n.dot\nEnd\n"
        draft.write_text(text)
        output = talk(["mail", "send"], [("hidden): ", "wrong"), ("hidden): ", PASSWORD), (ASK_TO, "not-an-address"),
                      (ASK_TO, "a@example.org, b@example.org"), (ASK_SUBJECT, "First message"), (ASK_SEND, "n")], ok=1)
        assert "Login rejected" in output and "Invalid address" in output and "Nothing was sent" in output and PASSWORD not in output
        assert not box.sent
        assert stored.stat().st_mode & 0o777 == 0o600 and PASSWORD.encode() not in stored.read_bytes()
        print("PASS: first start, password check, address check, cancel")

        # Send from a terminal; verify the signature of the transmitted text.
        output = talk(["mail", "send"], [(ASK_TO, "a@example.org, b@example.org"), (ASK_SUBJECT, "Grüße"), (ASK_SEND, ""), (ASK_SEND, "y")])
        assert "Sent to a@example.org, b@example.org (signed)" in output
        sender, recipients, raw = box.sent.pop()
        assert sender == "test@example.net" and recipients == ["a@example.org", "b@example.org"]
        message = BytesParser(policy=policy.default).parsebytes(raw)
        assert not message.defects and message["Subject"] == "Grüße" and message["From"] == "Test Person <test@example.net>"
        assert message["To"] == "a@example.org, b@example.org"
        assert plain(raw).startswith("Hello\n.\n.dot\nEnd\n") and "Viele Grüße" in plain(raw)
        (d / "body").write_bytes(raw.split(b"--" + message.get_boundary().encode())[1][2:-2])
        (d / "sig").write_bytes(message.get_payload()[1].get_payload(decode=True))
        subprocess.run([*gpg, "--verify", str(d / "sig"), str(d / "body")], check=True, capture_output=True)
        talk(["mail", "send", "-s", "x", "a@example.org"], [(ASK_SEND, "\x03")], ok=-2)
        assert not box.sent
        print("PASS: sending from a terminal, several recipients, valid signature, Ctrl+C")

        # Editor: cancel, empty text, no leftovers; real Vim; line by line without an editor.
        for editor, message in (("false", "Cancelled"), ("true", "empty")):
            env["EDITOR"] = editor
            assert message in talk(["mail", "send", "-s", "x", "a@example.org"], [], ok=1)
        env["EDITOR"] = ""
        if shutil.which("vim"):
            output = talk(["mail", "send", "-s", "Vim", "a@example.org"], [("INSERT", "Grüße from Vim\x1b:wq"), (ASK_SEND, "y")], enter="\r")
            assert "Send: Esc :wq" in output and plain(box.sent.pop()[2]).startswith("Grüße from Vim\n")
            assert "Nothing was sent" in talk(["mail", "send", "-s", "Vim", "a@example.org"], [("INSERT", "Gone\x1b:cq")], ok=1, enter="\r")
        assert not list(d.glob("sixok-*")) and not list(d.glob(".*.sw?")) and not (d / ".viminfo").exists()
        tools = d / "no-vim"
        tools.mkdir()
        for tool in ("curl", "gpg", "gpgconf", "gpg-agent"):
            (tools / tool).symlink_to(shutil.which(tool))
        path, env["PATH"] = env["PATH"], str(tools)
        talk(["mail", "send", "-s", "x", "a@example.org"], [("empty line:", "Line by line\n\x04"), (ASK_SEND, "y")])
        assert plain(box.sent.pop()[2]).startswith("Line by line\n")
        talk(["mail", "send", "-s", "x", "a@example.org"], [("empty line:", "\x03")], ok=-2)
        env["PATH"], env["EDITOR"] = path, f"cp {draft}"
        print("PASS: editor, Vim, cancel, no leftovers, input without an editor")

        # Account without an OpenPGP key: listing works, sending only unsigned after confirmation.
        output = talk(["account"], [("keep *): ", "9"), ("keep *): ", "2")])
        assert "* 1  test@example.net" in output and "Active account: nokey@example.net" in output
        talk(["mail"], [("hidden): ", PASSWORD)])
        assert (d / ".config/sixok/nokey@example.net.gpg").exists()
        output = talk(["mail", "send", "-s", "x", "a@example.org"], [("Send without a signature? (y/n): ", "y"), (ASK_SEND, "y")])
        assert "(unsigned)" in output
        sender, _, raw = box.sent.pop()
        assert sender == "nokey@example.net" and b"multipart/signed" not in raw and plain(raw).startswith("Hello")
        assert not BytesParser(policy=policy.default).parsebytes(raw).defects
        assert "no OpenPGP key" in run("mail", "send", "-s", "x", "a@example.org", text="x", ok=1)[1] and not box.sent
        output = talk(["mail", "-A", "send", "-s", "x", "a@example.org"], [("keep *): ", "1"), (ASK_SEND, "y")])
        assert "From: test@example.net" in output and box.sent.pop()[0] == "test@example.net"
        assert "* 2" in run("account")[0], "-A only applies to one call"
        run("account", "1")
        output = talk(["account", "password", "2"], [("hidden): ", PASSWORD)])
        assert "Account: nokey@example.net" in output and "* 1" in run("account")[0]
        print("PASS: switching accounts, account without a key, -A with and without a value, password per account")

        # Send from a pipe; encryption; large attachments.
        big = d / "Größe.bin"
        big.write_bytes(os.urandom(5_000_000))
        output, _ = run("mail", "send", "-e", "-s", "Secret", "-a", str(big), "test@example.net", text="Confidential")
        assert "signed, encrypted" in output
        raw = box.sent.pop()[2]
        assert b"Confidential" not in raw
        inner = subprocess.run([*gpg, "--decrypt"], input=BytesParser(policy=policy.default).parsebytes(raw).get_payload()[1].get_payload(decode=True), check=True, capture_output=True).stdout
        assert "Confidential" in plain(inner)
        attached = next(part for part in BytesParser(policy=policy.default).parsebytes(inner).walk() if part.get_filename() == "Größe.bin")
        assert attached.get_payload(decode=True) == big.read_bytes()
        print("PASS: pipe, encryption and an unchanged 5 MB attachment")

        # Report errors before the user writes: the confirmation never appears here.
        for extra in (["-a", str(d / "missing")], ["-a", str(d)], ["-e"]):
            assert "To: " not in talk(["mail", "send", "-s", "x", *extra, "stranger@example.org"], [], ok=1)
        box.reject = "gone@example.org"
        assert "rejected the message" in run("mail", "send", "-s", "x", "gone@example.org", text="x", ok=1)[1]
        assert not box.sent
        print("PASS: attachment, key and rejected recipient")

        # Listing: empty, few, unread, time zone, control characters, seen flag.
        assert run("mail") == ("", "No messages.\n") and run("mail", "-u") == ("", "No unread messages.\n")
        box.mails = {7: mail(7, True), 8: mail(8, False, "1 Jul 2026 23:30 -0200"), 9: mail(9, False, "broken")}
        assert run("mail")[0].splitlines() == [
            "?\tJörg <j@example.org>\t* 9 FETCH {99} No. 9[31m",
            "2026-07-02 03:30\tJörg <j@example.org>\t* 8 FETCH {99} No. 8[31m",
            "2026-12-21 11:00\tJörg <j@example.org>\t* 7 FETCH {99} No. 7[31m"]
        assert [line.split("No. ")[1][0] for line in run("mail", "-u")[0].splitlines()] == ["9", "8"]
        assert not box.mails[8][1], "listing must not mark messages as read"
        output, hint = run("mail", "-n", "1")
        assert len(output.splitlines()) == 1 and "Showing 1 of 3" in hint
        assert "No. 9" in talk(["mail"], [])
        print("PASS: listing, time zone, control characters, seen flag unchanged")

        # Large mailbox: a single search over everything would exceed the limits of curl.
        box.mails = {uid: mail(uid, uid != 100_003) for uid in range(100_000, 130_000)}
        box.connections = 0
        assert len(run("mail", "-n", "100")[0].splitlines()) == 100
        assert box.connections <= 3, box.connections
        assert "No. 100003" in run("mail", "-u")[0]
        print("PASS: mailbox with 30000 messages, at most 3 connections")

        # STARTTLS on the unencrypted ports.
        direct = (profile / "prefs.js").read_text()
        starttls = (PREFS % (imap_starttls, fpr, smtp_starttls)).replace('socketType", 3', 'socketType", 2').replace('try_ssl", 3', 'try_ssl", 2')
        (profile / "prefs.js").write_text(starttls)
        assert "No. 129999" in run("mail", "-n", "1")[0]
        run("mail", "send", "-s", "x", "a@example.org", text="x")
        assert box.sent.pop() and box.log.count("STARTTLS") >= 2
        (profile / "prefs.js").write_text(starttls.replace('socketType", 2', 'socketType", 0'))
        assert "without TLS" in run("mail", ok=1)[1]
        (profile / "prefs.js").write_text(direct)
        print("PASS: STARTTLS, no connection without TLS")

        # Password changed on the server.
        box.password = "new"
        run("mail", ok=3)
        assert "stored" in talk(["mail", "-n", "1"], [("hidden): ", "new")])
        run("mail")
        talk(["account", "password"], [("hidden): ", "new")])
        box.password = PASSWORD
        print("PASS: changed password")

        # Clear messages for network and certificate errors.
        certificate = env.pop("CURL_CA_BUNDLE")
        assert "certificate is invalid" in run("mail", ok=1)[1]
        env["CURL_CA_BUNDLE"] = certificate
        (profile / "prefs.js").write_text(PREFS % (1, fpr, 1))
        assert "Cannot reach the mail server" in run("mail", ok=1)[1]
        for tool in ("gpg", "gpgconf", "gpg-agent", "gpgsm"):
            if shutil.which(tool):
                (d / "bin").mkdir(exist_ok=True)
                (d / "bin" / tool).symlink_to(shutil.which(tool))
        env["PATH"] = str(d / "bin")
        assert "curl is not installed" in run("mail", ok=1)[1]
        print("PASS: messages for certificate, network and missing curl")
    finally:
        subprocess.run(["gpgconf", "--homedir", str(gnupg), "--kill", "gpg-agent"], capture_output=True)
