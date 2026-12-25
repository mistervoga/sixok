"""Real OpenPGP interoperability check. Uses disposable keys, no mail server."""
import os
import pathlib
import subprocess
import tempfile
from email import policy
from email.parser import BytesParser

ROOT = pathlib.Path(__file__).resolve().parent.parent

def gpg(home, *args, data=None):
    p = subprocess.run(["gpg", "--homedir", str(home), "--batch", "--pinentry-mode", "loopback", "--passphrase", "", *args], input=data, capture_output=True)
    if p.returncode:
        raise RuntimeError(p.stderr.decode(errors="replace"))
    return p.stdout

def create_key(home, uid):
    home.mkdir(mode=0o700)
    gpg(home, "--quick-generate-key", uid, "ed25519", "sign", "0")
    listing = gpg(home, "--with-colons", "--list-secret-keys").decode()
    fingerprint = next(line.split(":")[9] for line in listing.splitlines() if line.startswith("fpr:"))
    gpg(home, "--quick-add-key", fingerprint, "cv25519", "encr", "0")
    return fingerprint

with tempfile.TemporaryDirectory(prefix="sixok-real-crypto-") as temp:
    d = pathlib.Path(temp)
    sender, recipient = d / "sender", d / "recipient"
    try:
        own_fpr = create_key(sender, "Mail Test <test@example.net>")
        recipient_fpr = create_key(recipient, "Recipient Test <person@example.org>")
        gpg(sender, "--import", data=gpg(recipient, "--export", recipient_fpr))
        gpg(sender, "--quick-lsign-key", recipient_fpr)
        gpg(recipient, "--import", data=gpg(sender, "--export", own_fpr))
        env = dict(os.environ, GNUPGHOME=str(sender), MAIL_TEST_OWN_FPR=own_fpr, ASAN_OPTIONS="detect_leaks=0")
        p = subprocess.run([str(ROOT / "build/test-helper"), "crypto-live"], env=env, capture_output=True)
        if p.returncode:
            raise RuntimeError(p.stderr.decode(errors="replace"))
        encrypted = BytesParser(policy=policy.default).parsebytes(p.stdout)
        assert encrypted.get_content_type() == "multipart/encrypted"
        cipher = encrypted.get_payload()[1].get_payload(decode=True)
        inner = gpg(recipient, "--decrypt", data=cipher)
        signed = BytesParser(policy=policy.default).parsebytes(inner)
        assert signed.get_content_type() == "multipart/signed"
        marker = b"--" + signed.get_boundary().encode()
        signed_bytes = inner.split(marker)[1][2:-2]
        signature = signed.get_payload()[1].get_payload(decode=True)
        sigfile, bodyfile = d / "signature.asc", d / "body.mime"
        sigfile.write_bytes(signature)
        bodyfile.write_bytes(signed_bytes)
        gpg(recipient, "--verify", str(sigfile), str(bodyfile))
        assert "Secret Grüße 🌞" in signed.get_body(preferencelist=("plain",)).get_content()
        print("PASS: real signing, encryption, decryption by sender and recipient, GnuPG verification")
    finally:
        for home in (sender, recipient):
            if home.exists():
                subprocess.run(["gpgconf", "--homedir", str(home), "--kill", "gpg-agent"], capture_output=True)
