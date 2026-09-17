import argparse
import json
from pathlib import Path
import subprocess
import sys
from syntax import lex, Parser
from checker import Checker
from emitter import Emitter


def load(path, root, seen):
    path = path.resolve()
    if path in seen:
        return []
    seen.add(path)
    tokens = lex(path.read_text())
    output = []
    index = 0
    while index < len(tokens) - 1:
        if tokens[index].v == "import":
            index += 1
            parts = []
            while tokens[index].v != ";":
                parts.append(tokens[index].v)
                index += 1
            relative = "".join(parts).replace(".", "/") + ".mana"
            imported = path.parent / relative
            if not imported.is_file():
                imported = root / "std" / relative
            output.extend(load(imported, root, seen))
        else:
            output.append(tokens[index])
        index += 1
    return output


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["build", "check", "emit", "inspect"])
    parser.add_argument("source", nargs="?", default="mana.mana")
    parser.add_argument("-o", "--output", default=".mana/build/mana-stage1")
    args = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    tokens = load(Path(args.source), root, set())
    tokens.extend(lex(""))
    checker = Checker(Parser(tokens).prog()).run()
    if args.command == "check":
        print("ok")
        return 0
    if args.command == "inspect":
        print(json.dumps(checker.inspect, indent=2))
        return 0
    output = Path(args.output).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    cpp = output.with_suffix(".cpp")
    cpp.write_text(Emitter(checker).emit(root))
    if args.command == "emit":
        print(cpp)
        return 0
    command = [
        "clang++",
        "-std=c++20",
        "-O0",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-I",
        str(root / "std"),
        str(cpp),
        "-o",
        str(output),
    ]
    if sys.platform == "darwin":
        command.append("-Wl,-reproducible")
    return subprocess.call(command)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (SyntaxError, TypeError, ValueError, OSError) as error:
        print("mana bootstrap:", error, file=sys.stderr)
        sys.exit(1)
