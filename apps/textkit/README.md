# textkit

Text helpers for Mana programs: split words, count them, make slugs, wrap
lines, and title-case a phrase.

## Install

```sh
mana add https://github.com/manaforged/textkit.git
```

`mana add` records the dependency in `mana.toml` and pins its commit in
`mana.lock`.

## Usage

```mana
import textkit;

fn main() {
    print(textkit.slugify("Hello, World"));
    print(textkit.title_case("the road ahead"));
    for line in textkit.wrap("one two three four five", 9) {
        print(line);
    }
}
```

| Function | Result |
| --- | --- |
| `words(text)` | The runs of letters and digits in `text` |
| `frequencies(words)` | Each distinct word with its count, most frequent first, then alphabetical |
| `slugify(text)` | The ASCII letters and digits of `text` in lowercase, with each gap replaced by one `-` |
| `wrap(text, width)` | Lines of at most `width` characters, broken at spaces; a longer word gets its own line |
| `title_case(text)` | Each word with its first letter in uppercase and the rest in lowercase |

## License

MIT. See [LICENSE](LICENSE).
