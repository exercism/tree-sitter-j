(comment) @comment
(shebang) @keyword.directive

(number) @number
(string) @string
(text) @string

(primitive) @operator
(explicit_type) @type
(direct_type) @type

(assignment
  left: (identifier) @variable)
(for_statement
  name: (identifier) @variable)
(goto_statement
  label: (identifier) @label)
(label_statement
  label: (identifier) @label)

(identifier) @variable

[
  "=:"
  "=."
] @operator

[
  ":"
  "define"
  "Note"
] @keyword

[
  "if."
  "do."
  "else."
  "elseif."
  "select."
  "case."
  "fcase."
  "end."
] @keyword.conditional

[
  "while."
  "whilst."
  "for."
  "for_"
] @keyword.repeat

[
  (break_statement)
  (continue_statement)
] @keyword.repeat

[
  "try."
  "catch."
  "catchd."
  "catcht."
] @keyword.exception

(throw_statement) @keyword.exception

(return_statement) @keyword.return

[
  "assert."
  "goto_"
  "label_"
] @keyword

[
  "{{"
  "}}"
] @punctuation.special

[
  "("
  ")"
] @punctuation.bracket
