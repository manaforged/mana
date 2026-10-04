# Mana style

This is the style guide for the compiler, the standard library, and the
examples. It keeps the code base reading as one piece of work.

When a rule stops helping, change it, and apply the change to the
existing code in the same unit.

## Layout

### Limits

| Item | Limit |
| --- | --- |
| Indentation | Four spaces. Never tabs. |
| Authored line width | At most 100 columns. |
| Source file length | At most 400 lines. |
| End of file | One newline. |
| Trailing whitespace | None. |

### Blocks and statements

- Put the opening brace on the declaration or control-flow line.
- Use braces for every control-flow body, including one statement.
- Put one statement on each line.
- Keep explicit `return` and semicolons.
- Put one blank line between functions and between distinct steps in a
  function.
- Keep imports together at the start of the file.
- Import names explicitly.

### Wrapping

Calls and declarations stay on one line when they fit. When one
doesn't fit, wrap it like this:

- put one argument or parameter on each line.
- indent once.
- align the closing parenthesis with the start of the statement.
- use a trailing comma.

```mana
fn require_write(
    compiler: Compiler,
    value: Expr,
    token: Token,
) {
    diagnostic(token, "WRITE requires a writable binding or field");
}
```

### Spacing

- Use spaces around operators, including the `=` in named fields.
- Wrap a long expression before its operator.
- Break a long message into concatenated strings.
- Do not align columns by adding spaces between tokens.

```mana
return left == right
    || left.starts_with(right + ".")
    || right.starts_with(left + ".");
```

## Names and structure

### Names

- Use `snake_case` for functions, bindings, fields, and modules.
- Use `PascalCase` for types.
- Name predicates for the question they answer: `paths_overlap`,
  `is_str`, or `contains`.
- Use `compiler`, `parameter`, and `type_name`, not `c`, `param`, and
  `typ`.
- Short names are fine when they are established terms, such as `lhs`,
  `rhs`, and `id`.
- Name a function for the operation it owns.

### Functions and owners

- Keep each function focused on one operation.
- Separate independent parsing, validation, and emission work when that
  makes the contract easier to follow.
- Keep a cohesive operation together. File limits are not a reason to
  invent a generic manager or wrapper.
- Put shared language rules in their existing compiler owner. Authority
  checks belong in `compiler/authority.mana`.
- Every caller must use the same rule.

## Values and errors

### Bindings and copies

- Use `let` bindings by default.
- Use `var` when the binding must be assigned or grant WRITE.
- Spell `mut` at call sites as the surface page requires.
- Use `copy(value)` when both the source and the new value must remain
  available. Give each copy a reason.
- Do not shadow a name in one block.

### Construction

- Construct structs with named fields.
- Keep fields in declaration order unless evaluation order requires
  otherwise.
- Prefer a named intermediate value over a deeply nested call.

### Errors

- Reject invalid input at the boundary with a location and a concrete
  diagnostic.
- Use plain words in diagnostics, the README, and the guide. Say what
  the program cannot do and how to fix it. Compiler terms belong in
  the language reference.
- Do not turn an error into an empty result or a success status.
- Keep recoverable errors separate from broken compiler invariants.

### Comments, attributes, tests

- Keep comments out of source. Use precise names, small operations, and
  this guide to record conventions.
- An `example` declaration is the documentation form for a public entry
  point.
- Put an attribute on its own line before the declaration.
- Write new tests only in a requested test-writing task.

## Native code and generated snapshots

Each target has one generated assembly snapshot. Treat it as build
output, not source.

- They are exempt from formatting and line limits.
- Regenerate them from Mana.
- Never fix language behavior in a snapshot.

## Checks

- Run `./mana check-style` before you consider a unit complete. It
  checks source width, indentation, whitespace, and file length.
- The same check rejects the terms in `tests/jargon.txt` in compiler
  message phrases, the README, and the guide. Identifiers and serialized
  field names keep their technical spelling.
- `check-style` does not replace a review of names or structure.
- `./mana fmt` is the canonical source formatter.
- After a semantic change, rebuild Mana with Mana and run the affected
  existing checks.
- Record the checks that actually ran.
- Do not commit or push without authorization.

You'll find the commands, what `./mana verify` runs, and the two-step
rule for new syntax in [repo-map.md](repo-map.md).
