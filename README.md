# tree-sitter-j

This is a [tree-sitter](https://tree-sitter.github.io/) grammar for [J](https://www.jsoftware.com/).
Exercism's [representer](https://github.com/exercism/representer) uses it to parse solutions on the [J track](https://exercism.org/tracks/j).
It covers J 9.5, the version the track runs, including direct definitions (`{{ ... }}`).

## What it parses

J can't tell a verb from a noun until the code runs, so the grammar keeps each sentence as a flat `expression` of words in source order.
A word is an `identifier`, a `primitive`, a `number`, a `string`, a `parenthesized_expression` or a definition.
Each number in a list such as `1 2 3` is a node of its own.

The tree gives structure to:

- assignments (`a =: 1`, `a =. 1`, `'a b' =: 1 2` and `(names) =: 1 2`), with `left`, `operator` and `right` fields
- explicit definitions (`3 : 0`, `verb define`, `monad define`, `dyad define`, `define` and the others), with a `type` field and a `monad` body, and a `dyad` body after a line holding only `:`
- direct definitions (`{{ ... }}`), with an optional `type` such as `)m`
- nouns written as text: `0 : 0`, `noun define`, `{{)n ... }}` and `Note 'title'`, each with a `text` node
- control structures: `if.`, `elseif.`, `else.`, `select.`, `case.`, `fcase.`, `while.`, `whilst.`, `for.`, `for_name.`, `try.`, `catch.`, `catchd.`, `catcht.`, `return.`, `break.`, `continue.`, `throw.`, `assert.`, `goto_name.` and `label_name.`
- comments (`NB.`) and a first line starting `#!`

The external scanner in `src/scanner.c` reads the lines of explicit definitions and the text of nouns.

## What it doesn't parse yet

- An explicit definition is recognised only when `: 0` or `define` ends its line, as in `3 : 0`. A one-line definition such as `3 : 'y + 1'` parses as a number, a `:` primitive and a string.
- A locative such as `name_locale_` or `name__object` is one `identifier`.
- The names `x`, `y`, `u`, `v`, `m` and `n` inside a definition are plain identifiers.
- The text of `{{)n ... }}` ends at the first `}}`, wherever it is on the line.
- Brackets must balance on each line, so a sentence with a missing `)` gives an `ERROR` node.

## Building and testing

```sh
npx tree-sitter-cli@0.25.10 generate
npx tree-sitter-cli@0.25.10 test
```

The tests in `test/corpus/` use code from the J track's example solutions and tests, and hand-written snippets.
The generated `src/parser.c` is committed, and CI checks that it matches `grammar.js`.
