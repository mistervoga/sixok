"""MIME structure and command line checks."""
import email.policy
import os
import pathlib
import subprocess
import tempfile
from email.parser import BytesParser

ROOT = pathlib.Path(__file__).resolve().parent.parent
POLICY = email.policy.default

def run(args, data=None, ok=0):
    p = subprocess.run([str(x) for x in args], input=data, capture_output=True, env=ENV)
    assert p.returncode == ok, (args, p.returncode, p.stdout, p.stderr)
    assert b"AddressSanitizer" not in p.stderr and b"runtime error" not in p.stderr, p.stderr
    return p

with tempfile.TemporaryDirectory(prefix="sixok-tests-") as temp:
    d = pathlib.Path(temp)
    ENV = dict(os.environ, TEST_FOLDER=temp, ASAN_OPTIONS="detect_leaks=0")
    helper = ROOT / "build/test-helper"
    run([helper, "units"])
    print("PASS: Unicode, headers and recipient key policy")
    binary = bytes(range(256)) + b"\x00\r\n"
    attachment = d / "Grüße.bin"
    attachment.write_bytes(binary)
    p = run([helper, "build", attachment])
    msg = BytesParser(policy=POLICY).parsebytes(p.stdout)
    assert not msg.defects and msg.get_content_type() == "multipart/signed"
    marker = b"--" + msg.get_boundary().encode()
    assert p.stdout.split(marker)[1][2:-2] == (d / "body.mime").read_bytes()
    assert str(msg["Subject"]) == "Äöü with a very long subject 🌞 äöü äöü äöü äöü äöü äöü äöü äöü äöü"
    content = msg.get_payload()[0]
    assert content.get_content_type() == "multipart/mixed"
    assert "Hello <World> & Grüße 🌞" in content.get_body(preferencelist=("plain",)).get_content()
    assert ".x {color:red}" in content.get_body(preferencelist=("html",)).get_content()
    filepart = list(content.iter_attachments())[0]
    assert filepart.get_filename() == "Grüße.bin" and filepart.get_payload(decode=True) == binary
    encrypted = BytesParser(policy=POLICY).parsebytes(run([helper, "encrypted-wrap"]).stdout)
    assert encrypted.get_content_type() == "multipart/encrypted"
    assert encrypted.get_param("protocol") == "application/pgp-encrypted"
    assert encrypted.get_payload()[0].get_payload().strip() == "Version: 1"
    assert b"Hello" not in encrypted.as_bytes()
    print("PASS: RFC 3156 envelopes, unchanged signed bytes and binary UTF-8 attachments")

    profile = d / ".thunderbird/abc.default"
    profile.mkdir(parents=True)
    (d / ".thunderbird/profiles.ini").write_text("[Profile0]\nPath=abc.default\nDefault=1\n")
    (profile / "prefs.js").write_text('''user_pref("mail.identity.id1.useremail", "test@example.net");
user_pref("mail.identity.id1.fullName", "Test");
user_pref("mail.identity.id1.htmlSigText", "Test signature");
user_pref("mail.identity.id1.openpgp_key_id", "0123456789ABCDEF");
user_pref("mail.identity.id2.useremail", "second@example.org");
user_pref("mail.identity.id2.htmlSigText", "Second	signature");
user_pref("mail.identity.id2.smtpServer", "smtp2");
user_pref("mail.smtpserver.smtp2.hostname", "smtp.example.org");
user_pref("mail.smtpserver.smtp2.try_ssl", 2);
user_pref("mail.account.account1.identities", "id1");
user_pref("mail.account.account2.identities", "id2");
user_pref("mail.account.account2.server", "server2");
user_pref("mail.server.server2.type", "imap");
user_pref("mail.server.server2.hostname", "imap.example.org");
user_pref("mail.server.server2.socketType", 3);
user_pref("mail.accountmanager.defaultaccount", "account1");
''')
    empty_gpg = d / "gnupg"
    empty_gpg.mkdir(mode=0o700)
    ENV["GNUPGHOME"] = str(empty_gpg)
    cli = ROOT / "build/sixok"
    ENV["HOME"] = str(d)
    p = run([cli, "mail"], ok=1)
    assert b"sixok account password" in p.stderr
    assert run([cli, "account"]).stdout.decode() == "* 1  test@example.net\n  2  second@example.org\n"
    p = run([cli, "mail", "-A", "missing@example.org"], ok=1)
    assert b"test@example.net" in p.stderr and b"second@example.org" in p.stderr
    assert b"second@example.org" in run([cli, "mail", "-A", "2"], ok=1).stderr
    assert b"Active account: second@example.org" in run([cli, "account", "2"]).stdout
    assert run([cli, "account"]).stdout.decode() == "  1  test@example.net\n* 2  second@example.org\n"
    run([cli, "account", "TEST@example.net"])
    (d / ".config/sixok/account").write_text("removed@example.org")
    assert run([cli, "account"]).stdout.startswith(b"* 1")
    for args in (["read"], ["help"], ["send"], ["password"], ["-u"], ["-A"], ["mail", "x"], ["mail", "help"], ["mail", "-n", "0"], ["mail", "-n", "101"],
                 ["mail", "-n"], ["mail", "-e"], ["mail", "-s", "x"], ["mail", "send", "-u"], ["mail", "-A"], ["mail", "-A", "send"], ["mail", "-Asend"],
                 ["mail", "-A", "3"], ["mail", "-A", "0"], ["account", "3"], ["account", "1", "2"], ["account", "-u"], ["mail", "--nosuchoption"], ["mail", "-x"],
                 ["account", "password"], ["account", "password", "2"], ["account", "password", "1", "2"],
                 ["mail", "send"], ["mail", "send", "a@example.org"], ["mail", "send", "-s", "x"], ["mail", "send", "-s", "x", "a@example.org"],
                 ["mail", "send", "-s", "x", "a@example.org\nBcc: b@example.org"], ["mail", "send", "-s", "x\r\nBcc: b@example.org", "a@example.org"]):
        assert run([cli, *args], b"Text", ok=1).stderr.count(b"sixok: ") == 1, args
    for args in ([], ["-h"], ["--help"], ["mail", "-h"], ["mail", "send", "--help"], ["account", "-h"]):
        assert b"sixok mail send" in run([cli, *args]).stdout
    for args in (["-V"], ["--version"]):
        assert run([cli, *args]).stdout == b"sixok 0.9.0\n"
    print("PASS: help, version, account selection, errors and no sending without setup")
