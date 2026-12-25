"""Small IMAP/SMTP server with TLS for tests with the real curl. Localhost only."""
import base64
import re
import socketserver
import ssl
import subprocess
import threading

USER, PASSWORD = "test", 'se"cret\\: wörd'


class Mailbox:
    def __init__(self):
        self.mails = {}      # UID -> [bytes, seen]
        self.sent = []       # (sender, recipients, bytes)
        self.log = []        # commands
        self.connections = 0
        self.password = PASSWORD
        self.reject = None   # recipient that SMTP rejects


def handler(box, protocol):
    class Handler(socketserver.StreamRequestHandler):
        def send(self, text):
            self.wfile.write(text if isinstance(text, bytes) else text.encode())

        def upgrade(self):
            """STARTTLS: continue encrypted from here."""
            self.request = box.tls.wrap_socket(self.request, server_side=True)
            self.rfile, self.wfile = self.request.makefile("rb"), self.request.makefile("wb", 0)

        def plain(self, data):
            _, user, password = base64.b64decode(data).decode().split("\0")
            return user == USER and password == box.password

        def handle(self):
            box.connections += 1
            try:
                getattr(self, protocol)()
            except (ConnectionError, ssl.SSLError):
                pass

        def imap(self):
            self.send("* OK ready\r\n")
            while line := self.rfile.readline():
                tag, _, command = line.decode().rstrip("\r\n").partition(" ")
                box.log.append(command)
                name = command.upper()
                if name == "CAPABILITY":
                    self.send(f"* CAPABILITY IMAP4rev1 STARTTLS AUTH=PLAIN SASL-IR\r\n{tag} OK\r\n")
                elif name == "STARTTLS":
                    self.send(f"{tag} OK\r\n")
                    self.upgrade()
                elif name.startswith("AUTHENTICATE PLAIN"):
                    data = command.split(" ")[2] if command.count(" ") > 1 else None
                    if data is None:
                        self.send("+ \r\n")
                        data = self.rfile.readline().decode().strip()
                    if self.plain(data):
                        self.send(f"{tag} OK logged in\r\n")
                    else:
                        self.send(f"{tag} NO [AUTHENTICATIONFAILED] wrong\r\n")
                elif name.startswith("SELECT"):
                    self.send(f"* {len(box.mails)} EXISTS\r\n* OK [UIDVALIDITY 5] ok\r\n{tag} OK [READ-WRITE] ok\r\n")
                elif name.startswith("STATUS INBOX"):
                    unseen = sum(not mail[1] for mail in box.mails.values())
                    self.send(f'* STATUS "INBOX" (MESSAGES {len(box.mails)} UNSEEN {unseen})\r\n{tag} OK\r\n')
                elif match := re.match(r"UID SEARCH (\d+):(\d+)( UNSEEN)?$", command):
                    part = sorted(box.mails)[int(match[1]) - 1:int(match[2])]
                    uids = [str(u) for u in part if not match[3] or not box.mails[u][1]]
                    self.send(f"* SEARCH{''.join(' ' + u for u in uids)}\r\n{tag} OK\r\n")
                elif match := re.match(r"UID FETCH ([\d,]+) \(?.*BODY(\.PEEK)?\[HEADER", command):
                    for uid in map(int, match[1].split(",")):
                        head = box.mails[uid][0].split(b"\r\n\r\n")[0] + b"\r\n"
                        fields = re.findall(rb"(?im)^(?:date|from|subject):.*(?:\r\n[ \t].*)*\r\n", head)
                        data = b"".join(fields) + b"\r\n"
                        if not match[2]:
                            box.mails[uid][1] = True
                        self.send(b"* %d FETCH (UID %d BODY[HEADER.FIELDS (DATE FROM SUBJECT)] {%d}\r\n%s)\r\n" % (uid, uid, len(data), data))
                    self.send(f"{tag} OK\r\n")
                elif name == "LOGOUT":
                    self.send(f"* BYE\r\n{tag} OK\r\n")
                    return
                else:
                    self.send(f"{tag} {'OK' if name == 'NOOP' else 'BAD unknown'}\r\n")

        def smtp(self):
            self.send("220 ready\r\n")
            sender, recipients = None, []
            while line := self.rfile.readline():
                command = line.decode().rstrip("\r\n")
                box.log.append(command)
                name = command.upper()
                if name.startswith("EHLO"):
                    self.send("250-localhost\r\n250-STARTTLS\r\n250-AUTH PLAIN\r\n250 8BITMIME\r\n")
                elif name == "STARTTLS":
                    self.send("220 go\r\n")
                    self.upgrade()
                elif name.startswith("AUTH PLAIN"):
                    data = command.split(" ")[2:]
                    if not data:
                        self.send("334 \r\n")
                        data = [self.rfile.readline().decode().strip()]
                    self.send("235 ok\r\n" if self.plain(data[0]) else "535 wrong\r\n")
                elif name.startswith("MAIL FROM"):
                    sender = re.search("<(.*?)>", command)[1]
                    self.send("250 ok\r\n")
                elif name.startswith("RCPT TO"):
                    address = re.search("<(.*?)>", command)[1]
                    recipients.append(address)
                    self.send("550 unknown\r\n" if address == box.reject else "250 ok\r\n")
                elif name == "DATA":
                    self.send("354 go\r\n")
                    lines = []
                    while (line := self.rfile.readline()) != b".\r\n":
                        if not line:
                            return
                        lines.append(line[1:] if line.startswith(b".") else line)
                    box.sent.append((sender, recipients, b"".join(lines)))
                    self.send("250 accepted\r\n")
                elif name == "QUIT":
                    self.send("221 bye\r\n")
                    return
                else:
                    self.send("502 unknown\r\n")
    return Handler


def start(folder):
    """Returns (mailbox, [IMAP, SMTP, IMAP-STARTTLS, SMTP-STARTTLS], certificate)."""
    cert, key = folder / "cert.pem", folder / "key.pem"
    subprocess.run(["openssl", "req", "-x509", "-newkey", "ec", "-pkeyopt", "ec_paramgen_curve:prime256v1", "-nodes", "-days", "2", "-subj", "/CN=localhost",
                    "-addext", "subjectAltName=DNS:localhost", "-keyout", str(key), "-out", str(cert)], check=True, capture_output=True)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(cert, key)
    box, ports = Mailbox(), []
    box.tls = context

    class Server(socketserver.ThreadingTCPServer):
        daemon_threads = True

        def get_request(self):
            connection, address = super().get_request()
            return (context.wrap_socket(connection, server_side=True) if self.direct else connection), address

        def handle_error(self, request, client_address):
            pass

    for protocol, direct in (("imap", True), ("smtp", True), ("imap", False), ("smtp", False)):
        server = Server(("127.0.0.1", 0), handler(box, protocol))
        server.direct = direct
        threading.Thread(target=server.serve_forever, daemon=True).start()
        ports.append(server.server_address[1])
    return box, ports, cert
