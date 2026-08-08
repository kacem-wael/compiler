# compiler

A small compiler for a Pascal-like language, written from scratch in C.

It takes a source file (`codeSource.txt`), runs it through a hand-written lexical
analyser and a recursive-descent parser, checks types against a symbol table, and
emits stack-machine intermediate code to `codeInterm.txt`.

Course project — *Techniques de Compilation*. The source comments and diagnostics
are in French.

## Pipeline

```mermaid
flowchart LR
    A[codeSource.txt] --> B[Lexical analyser<br/>DFA / analyLex]
    B -->|tokens| C[Parser<br/>recursive descent]
    C --> D[Symbol table<br/>+ type checking]
    C --> E[Code generator<br/>emettre]
    E --> F[codeInterm.txt]
```

## Build

Requires a C compiler (tested with GCC / MinGW-w64 15.1.0).

```bash
gcc -Wall -o compiler main.c compiler.c
```

On Windows:

```bash
gcc -Wall -o compiler.exe main.c compiler.c
```

## Run

The input and output filenames are hard-coded. Put your program in
`codeSource.txt` next to the executable and run it:

```bash
./compiler
```

The compiler prints the symbol table and the generated code to the terminal, and
writes the intermediate code to `codeInterm.txt`.

## Example

`codeSource.txt`:

```pascal
program test;
var x, y : integer;
begin
  x := 10;
  y := 20;
  if x < y then
    x := x + y
  else
    x := x - y;
  write(x)
end.
```

Produces `codeInterm.txt`:

```
Empiler 10
Valeurg @1
:=
Empiler 20
Valeurg @2
:=
Valeurd @1
Valeurd @2
Comparer-si-inf
Allersifaux Etiq1
Valeurd @1
Valeurd @2
+
Valeurg @1
:=
Allera Etiq2
Etiq1:
Valeurd @1
Valeurd @2
-
Valeurg @1
:=
Etiq2:
Valeurd @1
Ecrire
Halte
```

and the symbol table:

```
Pos | Nom           | Type       | Adresse
----+---------------+------------+---------
  0 | test          | non défini | @0
  1 | x             | integer    | @1
  2 | y             | integer    | @2
```

## Language

### Grammar

The parser implements this LL(1) grammar, one function per non-terminal:

```
P              -> program id ; Dcl' Inst_compose .

Dcl'           -> var id { , id } : Type ; Dcl'
                | ε
Type           -> integer | char

Inst_compose   -> begin Liste_inst end
Liste_inst     -> I Liste_inst'
Liste_inst'    -> ; I Liste_inst'
                | ε

I              -> id := Exp_simple
                | if Exp then I else I
                | while Exp do I
                | read ( id )    | readln ( id )
                | write ( id )   | writeln ( id )
                | Inst_compose

Exp            -> Exp_simple Exp'
Exp'           -> oprel Exp_simple | ε
Exp_simple     -> Terme Exp_simple'
Exp_simple'    -> opadd Terme Exp_simple' | ε
Terme          -> Facteur Terme'
Terme'         -> opmul Facteur Terme' | ε
Facteur        -> id | nb | ( Exp_simple )
```

### Lexical elements

- **Keywords:** `program`, `var`, `integer`, `char`, `begin`, `end`, `if`, `then`,
  `else`, `while`, `do`, `read`, `readln`, `write`, `writeln`
- **Identifiers:** letter followed by letters or digits. Case-insensitive —
  everything is folded to lower case.
- **Numbers:** unsigned integers.
- **Comments:** `(* ... *)`, not nested. An unterminated comment is a lexical error.
- **Punctuation:** `;` `.` `,` `:` `(` `)` and the assignment operator `:=`

Operators, with the attribute value the lexer attaches to each token:

| Class    | Code | Operators (attribute) |
|----------|------|-----------------------|
| `OPREL`  | 24   | `=` 1, `<>` 2, `<` 3, `<=` 4, `>` 5, `>=` 6 |
| `OPADD`  | 25   | `+` 1, `-` 2, `\|\|` 3 |
| `OPMUL`  | 26   | `*` 1, `/` 2, `%` 3, `&&` 4 |

### Token codes

Defined in `compiler.h`:

| Token | Code | Token | Code | Token | Code |
|-------|------|-------|------|-------|------|
| `PROGRAM` | 1 | `END` | 11 | `PO` (`(`) | 22 |
| `ID` | 2 | `OPAFF` (`:=`) | 12 | `PF` (`)`) | 23 |
| `PV` (`;`) | 3 | `IF` | 13 | `OPREL` | 24 |
| `POINT` (`.`) | 4 | `THEN` | 14 | `OPADD` | 25 |
| `VAR` | 5 | `ELSE` | 15 | `OPMUL` | 26 |
| `DEUXPOINTS` (`:`) | 6 | `WHILE` | 16 | `NB` | 27 |
| `VIRGULE` (`,`) | 7 | `DO` | 17 | `FIN` (EOF) | 100 |
| `INTEGER` | 8 | `READ` | 18 | | |
| `CHAR` | 9 | `READLN` | 19 | | |
| `BEGIN` | 10 | `WRITE` | 20 | | |
| | | `WRITELN` | 21 | | |

## Intermediate code

The target is a simple stack machine. `@n` is the address of the identifier at
position `n` in the symbol table.

| Instruction | Meaning |
|-------------|---------|
| `Empiler n` | Push the constant `n` |
| `Valeurd @a` | Push the *value* of the variable at `@a` (r-value) |
| `Valeurg @a` | Push the *address* of the variable at `@a` (l-value) |
| `:=` | Pop a value and an address, store the value |
| `+` `-` `*` `/` `%` | Pop two operands, push the result |
| `\|\|` `&&` | Logical or / and |
| `Comparer-si-egal` | Pop two operands, push the result of `=` |
| `Comparer-si-diff` | … of `<>` |
| `Comparer-si-inf` | … of `<` |
| `Comparer-si-infegal` | … of `<=` |
| `Comparer-si-sup` | … of `>` |
| `Comparer-si-supegal` | … of `>=` |
| `Allersifaux EtiqN` | Pop a value, jump to `EtiqN` if it is false |
| `Allera EtiqN` | Unconditional jump to `EtiqN` |
| `EtiqN:` | Label definition |
| `Lire` / `LireLn` | Read a value onto the stack |
| `Ecrire` / `EcrireLn` | Pop a value and print it |
| `Halte` | End of program |

## How it works

### Lexical analysis — `analyLex()` in `compiler.c`

A hand-coded deterministic automaton driven by a `switch` on the current state.
Characters are pulled one at a time with `fgetc`, and `Reculer()` pushes back the
one-character lookahead with `fseek` when a token ends.

| State | Role |
|-------|------|
| 0 | Start: skip whitespace, dispatch on the first character |
| 1 → 2 | Accumulate an identifier, then classify it as a keyword or an `ID` |
| 3 → 4 | Accumulate a number, then convert it with `atoi` |
| 5 | Saw `<` — decide between `<`, `<=`, `<>` |
| 10 | Saw `>` — decide between `>`, `>=` |
| 15 | Saw `:` — decide between `:` and `:=` |
| 50 | Inside a `(* ... *)` comment |

Each token is returned as a `Token { ul, att }` pair: `ul` is the lexical unit
(the token code) and `att` its attribute — the symbol table index for an `ID`,
the numeric value for an `NB`, the operator variant for `OPREL`/`OPADD`/`OPMUL`.

### Symbol table — `RangerId()`

A flat array of `Identificateur { nom, type, adresse }`, capacity 200. Every new
name is appended with type `-1` (undefined) and an address equal to its index;
`Dcl'` then back-patches the type of each name in a declaration list once the
`: Type` part has been parsed.

### Parsing and code generation

One function per non-terminal, each consuming tokens through `accepter()`, which
checks the current token and advances. Code is emitted inline during the parse by
`emettre()`, so no AST is built. Labels for `if` and `while` come from a global
counter in `creer_etiq()`.

Type checking is done by `compatible()` at assignments: the declared type of the
target must match the type of the expression, with integer literals treated as
`integer`.

Any lexical, syntactic, or type error prints a message and exits immediately —
there is no error recovery, so only the first error is reported.

## Project structure

```
compiler.h        Token codes, Token and Identificateur types, shared declarations
compiler.c        Lexical analyser, symbol table, parser, code generation
main.c            Entry point: opens the files, drives the parse, prints the results
codeSource.txt    Input program
codeInterm.txt    Generated intermediate code
```

## Current limitations

Worth knowing before extending the project:

- `if` always requires an `else` branch; there is no `if ... then` alone.
- `read`, `readln`, `write` and `writeln` accept a single identifier — not an
  expression or a literal.
- The right-hand side of an assignment is an `Exp_simple`, so comparisons are only
  allowed in `if` and `while` conditions, not in `x := a < b`.
- `char` is accepted in declarations but the lexer has no character literals, so a
  `char` variable can never be assigned.
- The program name goes into the symbol table like any other identifier and keeps
  the undefined type `-1`.
- Using an undeclared variable is only caught indirectly, through the type check on
  assignment.
- The parser prints `DEBUG:` traces to stdout on every declaration, factor and
  assignment.
- `Liste_id()` and `Liste_id_prime()` are leftovers — `Dcl_prime()` parses
  declaration lists itself so it can back-patch the types.
