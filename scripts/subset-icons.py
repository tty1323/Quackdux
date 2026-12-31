#!/usr/bin/env python3
"""Keeps only the Material Design icons the UI uses, in the font and in the CSS.

Run it after using a new mdi- icon, or the icon will be blank. Needs python-fonttools and python-brotli.
The full font and rules are read from git history.
"""
import pathlib
import re
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
REL = "src/ui/impl/webview/lib/soundux-ui/"
UI = ROOT / REL
FULL = "aeb9438"  # last known commit with the whole font
CSS = "css/chunk-vendors.2ddcaea1.css"
RULE = re.compile(r'\.(mdi-[a-z0-9-]+)::?before\{content:"([^"]*)"\}')
FACE = re.compile(r"@font-face\{font-family:Material Design Icons;[^}]*\}")


def original(path):
    return subprocess.check_output(["git", "-C", str(ROOT), "show", f"{FULL}:{REL}{path}"])


def codepoint(content):
    return int(content[1:], 16) if content.startswith("\\") else ord(content)


icons = dict(RULE.findall(original(CSS).decode()))
used = set()
for source in [UI / "index.html", *UI.glob("js/*.js")]:
    used.update(re.findall(r"mdi-[a-z0-9-]+", source.read_text()))
used = sorted(used & icons.keys())

with tempfile.TemporaryDirectory() as tmp:
    full = pathlib.Path(tmp) / "full.woff2"
    full.write_bytes(original("fonts/materialdesignicons-webfont.7a44ea19.woff2"))
    # U+F68C is the glyph of mdi-blank, which keeps its own rule
    points = ",".join(["F68C"] + [f"{codepoint(icons[name]):X}" for name in used])
    subprocess.check_call(
        ["pyftsubset", str(full), f"--unicodes={points}", "--flavor=woff2",
         f"--output-file={UI / 'fonts/materialdesignicons-subset.woff2'}"]
    )

css = (UI / CSS).read_text()
css = RULE.sub("", css)
css = FACE.sub(
    "@font-face{font-family:Material Design Icons;"
    'src:url(../fonts/materialdesignicons-subset.woff2) format("woff2");font-weight:400;font-style:normal}',
    css,
)
css = css.rstrip("\n") + "".join(f'.{name}:before{{content:"{icons[name]}"}}' for name in used) + "\n"
(UI / CSS).write_text(css)
print(f"{len(used)} icons kept")
