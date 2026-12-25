"""Checks that code, help, man page and reference match."""
import pathlib
import re
import subprocess

ROOT = pathlib.Path(__file__).resolve().parent.parent

missing = []
for path in sorted(ROOT.glob("src/**/*.[ch]")):
    lines = path.read_text().splitlines()
    for number, line in enumerate(lines):
        internal = path.suffix == ".c" and re.match(r"(static [^=;]*?|int main)\(", line)
        public = path.suffix == ".h" and re.match(r"(?!typedef|struct|#)\w.*\(", line)
        if (internal or public) and not lines[number - 1].rstrip().endswith("*/"):
            missing.append(f"{path.relative_to(ROOT)}:{number + 1}: {line}")
assert not missing, "Undocumented:\n" + "\n".join(missing)

source = (ROOT / "src/mail/options.c").read_text()
options = [(f"--{name}", f"-{short}") for name, short in re.findall(r'\{"(\w+)", \w+, NULL, \'(\w)\'\}', source)] + [("--version", "-V")]
assert len(options) == 8, options
commands = ["mail", "mail send", "account", "account password"]
texts = {
    "Help": subprocess.run([str(ROOT / "build/sixok"), "-h"], check=True, capture_output=True, text=True).stdout,
    "Man page": (ROOT / "man/sixok.1").read_text().replace("\\-", "-"),
    "Reference": (ROOT / "docs/reference.md").read_text(),
}
for name, text in texts.items():
    for names in options:
        for option in names:
            assert re.search(rf"(?<![\w-]){option}(?!\w)", text), f"{name}: {option} is missing"

    for command in commands:
        assert re.search(rf"sixok {command}\b", re.sub(r"\\f.", "", text)), f"{name}: sixok {command} is missing"

version = re.search(r'SIXOK_VERSION "(.*?)"', (ROOT / "src/config.h").read_text())[1]
assert f'"sixok {version}"' in texts["Man page"], "outdated version in the man page"
for page in [ROOT / "README.md", ROOT / "CONTRIBUTING.md", *ROOT.glob("docs/*.md")]:
    for link in re.findall(r"\]\((?!http)([^)#]+)", page.read_text()):
        assert (page.parent / link).exists(), f"{page.name}: {link} is missing"
print("PASS: all functions are described; options, version and links match")
