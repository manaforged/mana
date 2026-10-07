# A command-line tool

In this chapter you'll build `wordfreq`, a tool that counts the words in
files and prints the most common ones. It's a real command-line program,
with options, help text, and color when it writes to a terminal:

```text
$ wordfreq --top 3 --ignore-case story.txt
3	the
1	and
1	cat
```

```mana
import cli;
import fs;
import io.{IOError};
import map.{Map};
import process;
import term;
import term.{Color, Stream};

@derive(Command)
struct Args {
    top: int = 5;
    ignore_case: bool;
    files: List[str];
}

struct Count {
    word: str;
    total: int;
}

fn count_words(counts: mut Map[str, int], text: str, ignore_case: bool) {
    for raw in text.split_whitespace() {
        let word = if ignore_case { raw.lower() } else { raw.to_str() };
        let seen = counts.at(word) ?? 0;
        counts.insert(word, seen + 1);
    }
}

fn ranked(counts: Map[str, int]) -> List[Count] {
    var list: List[Count] = [];
    for word in counts.keys() {
        list.push(Count(word = copy(word), total = counts.at(word) ?? 0));
    }
    list.sort_by(fn(a, b) {
        if a.total != b.total {
            return b.total.cmp(a.total);
        }
        return a.word.cmp(b.word);
    });
    return list;
}

@effects(fs, process)
fn run(args: Args) ! IOError {
    var counts: Map[str, int] = Map();
    for path in args.files {
        count_words(mut counts, fs.read_str(path)?, args.ignore_case);
    }
    let colored = term.colors_enabled(Stream.Stdout);
    var shown = 0;
    for entry in ranked(counts) {
        if shown == args.top {
            break;
        }
        let word = if colored { term.paint(entry.word, Color.Green) } else { copy(entry.word) };
        print(f"{entry.total}\t{word}");
        shown += 1;
    }
    return .Ok;
}

@effects(fs, process)
fn main() {
    let args = Args.parse();
    if args.files.is_empty() {
        eprint("usage: wordfreq [--top N] [--ignore-case] FILE...");
        process.exit(2);
    }
    match run(args) {
        .Ok => {},
        .Err(error) => {
            eprint(f"wordfreq: {error}");
            process.exit(1);
        },
    }
}
```

## Arguments

`@derive(Command)` turns a struct into a command-line parser. You
describe the options as fields, and Mana builds the parser:

- An `int` or `str` field becomes an option that takes a value:
  `--top 3`. The field default is the option default.
- A `bool` field becomes a flag: `--ignore-case`. Underscores in the
  field name become dashes.
- A `List[str]` field collects the positional arguments.

`Args.parse()` reads `process.args()`. You get help for `--help` and an
error message for an unknown option without writing either:

```text
$ wordfreq --help
usage: wordfreq [options] ARGS

options:
      --top VALUE
      --ignore-case
  -h, --help                show this help
```

When you need subcommands or repeated options, build a `cli.Cli` spec by
hand and call `cli.parse`.

## Maps

`wordfreq` keeps its counts in a `Map[str, int]` that maps each word to
its count.

- `counts.at(word)` returns an `Option`, so `?? 0` gives the count or
  zero.
- `counts.insert(word, ...)` gives the map ownership of the key.
- `counts.keys()` iterates over the keys.

## Sorting

`sort_by` takes a closure that compares two elements and returns an
`Ordering`. `b.total.cmp(a.total)` sorts from high to low. The word
breaks ties, so the output doesn't depend on map order.

## Unicode text

- `split_whitespace` splits on every Unicode white-space character.
- `lower` maps every letter that has a simple lowercase form.

So with `--ignore-case`, `Élan` and `élan` count as one word.

## Terminal color

`term.colors_enabled(Stream.Stdout)` is true only when standard output
is a terminal and `NO_COLOR` is not set. On Windows it also turns on
ANSI color in the console. When you send the output to a file or a
pipe, `wordfreq` prints plain text.

## Exit status

`process.exit(2)` ends the program with status 2 for a usage error, and
`process.exit(1)` with status 1 for a failure. A `main` that returns
normally exits with status 0.

Next: [Typed data](05-typed-data.md).
