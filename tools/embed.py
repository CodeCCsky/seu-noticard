#!/usr/bin/env python3
"""把 web/ 下的页面资源生成 src/web/assets.cpp。"""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB_DIR = ROOT / "web"
OUT_FILE = ROOT / "src" / "web" / "assets.cpp"
DELIMITER = "nc_asset"
MAX_CHUNK_BYTES = 8000

ASSETS = [
    ("index_html", "index.html"),
    ("app_css", "app.css"),
    ("app_js", "app.js"),
    ("mock_items", "mock.json"),
]


def split_chunks(text):
    """按行累计，切成每块不超过 MAX_CHUNK_BYTES 个 UTF-8 字节。"""
    chunks = []
    current = []
    current_bytes = 0
    for line in text.splitlines(keepends=True):
        line_bytes = len(line.encode("utf-8"))
        if line_bytes > MAX_CHUNK_BYTES:
            raise SystemExit("单行超过 %d 字节，无法切块" % MAX_CHUNK_BYTES)
        if current and current_bytes + line_bytes > MAX_CHUNK_BYTES:
            chunks.append("".join(current))
            current = []
            current_bytes = 0
        current.append(line)
        current_bytes += line_bytes
    if current:
        chunks.append("".join(current))
    return chunks


def function_source(name, filename):
    text = (WEB_DIR / filename).read_text(encoding="utf-8-sig")
    if ')' + DELIMITER + '"' in text:
        raise SystemExit(filename + " 里出现了 raw string 结束标记")
    chunks = split_chunks(text)
    lines = ["const char* " + name + "() {"]
    for i, chunk in enumerate(chunks):
        suffix = ";" if i == len(chunks) - 1 else ""
        prefix = "    return " if i == 0 else "        "
        lines.append(prefix + 'R"' + DELIMITER + '(' + chunk + ')' + DELIMITER + '"' + suffix)
    lines.append("}")
    return "\n".join(lines)


def main():
    sources = [
        "/*",
        "本文件由 tools/embed.py 生成，不要手工修改。",
        "源文件：web/index.html、web/app.css、web/app.js、web/mock.json",
        "生成命令：python tools/embed.py",
        "*/",
        "#include \"web/assets.h\"",
        "",
        "namespace nc {",
        "namespace web {",
        "namespace assets {",
        "",
    ]
    for name, filename in ASSETS:
        sources.append(function_source(name, filename))
        sources.append("")
    sources += [
        "}  // namespace assets",
        "}  // namespace web",
        "}  // namespace nc",
        "",
    ]
    OUT_FILE.parent.mkdir(parents=True, exist_ok=True)
    with open(OUT_FILE, "w", encoding="utf-8", newline="\n") as out:
        out.write("\n".join(sources))
    print("wrote " + OUT_FILE.relative_to(ROOT).as_posix())


if __name__ == "__main__":
    main()
