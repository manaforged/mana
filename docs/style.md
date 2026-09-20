# Mana style

This guide applies to the compiler, standard library, and examples. Change it
when a rule stops helping. Apply each change to the existing code in the same unit.

## Layout

- Use four spaces. Never use tabs for indentation.
- Keep authored lines at or below 100 columns and source files at or below 400 lines.
- Put the opening brace on the declaration or control-flow line.
- Use braces for every control-flow body, including one statement.
- Put one statement on each line. Keep explicit `return` and semicolons.
- Put one blank line between functions and between distinct steps in a function.
- Keep imports together at the start of the file. Import names explicitly.
- End every file with one newline. Remove trailing whitespace.

Calls and declarations stay on one line when they fit. When they wrap, put one
argument or parameter on each line, indent once, and align the closing parenthesis
with the start of the statement. Use a trailing comma.

```mana
fn require_write(
    compiler: Compiler,
    value: Expr,
    token: Token,
) {
    diagnostic(token, "WRITE requires a writable binding or field");
}
```

Use spaces around operators, including the `=` in named fields. Wrap a long
expression before its operator. Break a long message into concatenated strings.
Do not align columns by adding spaces between tokens.

```mana
return left == right
    || text_starts(left, right + ".")
    || text_starts(right, left + ".");
```

## Names and structure

Use `snake_case` for functions, bindings, fields, and modules. Use `PascalCase`
for types. Name predicates for the question they answer: `paths_overlap`,
`valid_type`, or `contains`.

Use `compiler`, `parameter`, and `type_name`, rather than `c`, `param`, and
`typ`. Short names are fine when they are established terms, such as `lhs`,
`rhs`, and `id`. Name a function for the operation it owns.

Keep each function focused on one operation. Separate independent parsing,
validation, and emission work when that makes the contract easier to follow.
Keep a cohesive operation together. File limits are not a reason to invent a
generic manager or wrapper.

Put shared language rules in their existing compiler owner. Authority checks
belong in `compiler/authority.mana`. Every caller must use the same rule.

## Values and errors

Use immutable bindings by default. Add `mut` when the binding must grant WRITE.
Spell ownership transfers with `own` at call sites. Use `copy(value)` when both
the source and the new value must remain available. Give each copy a reason.

Construct structs with named fields. Keep fields in declaration order unless
evaluation order requires otherwise. Prefer a named intermediate value over
a deeply nested call.

Reject invalid input at the boundary with a location and a concrete diagnostic.
Do not turn an error into an empty result or a success status. Keep recoverable
errors separate from broken compiler invariants.

Keep comments out of source. Use precise names, small operations, and this guide
to record conventions. Write new tests only in a requested test-writing task.

## Native code and generated snapshots

The same indentation and width rules apply to authored C++. `.clang-format`
owns its mechanical layout.

The generated snapshot is one C++ file. It is exempt from formatting and line
limits. Regenerate it from Mana; never fix language behavior in the snapshot.
Snapshot regeneration does not require a formatter. The bootstrap needs
`clang++` while the C++ backend remains in use.

## Checks

Run `./mana check-style` before considering a unit complete. It checks source
width, indentation, whitespace, and file length. It does not replace a review
of names or structure. Mana does not have a canonical source formatter yet.

Format authored C++ with `clang-format -i std/*.hpp`. Regenerate the compiler
snapshot with `./mana snapshot`. Run `./mana verify` to rebuild the compiler
through three stages, compare emitted C++, check snapshot freshness, and run
the examples and conformance cases.

After a semantic change, rebuild Mana with Mana and run the affected existing
checks. Record the checks that actually ran. Do not commit or push without
authorization.
