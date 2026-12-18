# calc-parser-c

An arithmetic expression calculator in C, built as a learning project
around one idea: the **recursive descent parser**. Instead of evaluating
left to right and special-casing operator precedence, the grammar itself
encodes the precedence.

## Features

- Operators `+  -  *  /  %  ^` with the usual precedence.
  `^` is right-associative: `2^3^2 = 512`, and `-2^2 = -4`.
- Parentheses, decimal numbers, and unary minus/plus (`-5`, `2 * -3`).
- Clear errors for division/modulo by zero and malformed expressions.
- Functions `sqrt`, `abs`, `floor`, `ceil` and constants `pi`, `e`.
- Variables: `x = 3 + 4`, then use `x` in later expressions
  (interactive mode). `ans` always holds the last result.
- Two modes: one expression from the command line, or interactive.

## Build and run

```sh
make
./calc "2 + 3 * (4 - 1)"   # one expression
./calc                     # interactive mode, "quit" to exit
```

Requires a C11 compiler; links against the math library (`-lm`).

## Examples

```text
$ ./calc "2 + 3 * 4"
14
$ ./calc "(2 + 3) * 4"
20
$ ./calc 10 / 4
2.5
$ ./calc "-(3 + 2)"
-5
$ ./calc
calc> x = 3 + 4
7
calc> x * ans
49
calc> sqrt(ans)
7
$ ./calc "1 / 0"
error: division by zero
```

## The grammar

```text
expression := term   { ('+' | '-') term }
term       := factor { ('*' | '/' | '%') factor }
factor     := ('-' | '+') factor | power
power      := primary [ '^' factor ]
primary    := '(' expression ')' | number | variable | function
```

Each rule is one function (`parse_expression`, `parse_term`,
`parse_factor`, `parse_power`, `parse_primary`). Because `expression` calls `term` and `term` calls
`factor`, a `*` is always resolved before the surrounding `+` — that is
where precedence comes from, with no priority table. Parentheses simply
restart the grammar at `expression`.

## Tests

```sh
make test
```

Runs `tests/run_tests.sh`, which checks results (precedence,
parentheses, decimals, unary minus) and error cases (division by zero,
unbalanced parentheses, trailing garbage).

## Limitations

- Numbers are `double`s, so results use floating-point arithmetic.
- Error messages name the problem but not the exact position.
