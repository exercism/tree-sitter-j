/**
 * @file Tree-sitter grammar for J, used by Exercism's representer
 * @author Exercism
 * @license MIT
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

// J can't tell a verb from a noun until it runs, so a sentence is a flat run
// of words. The grammar only gives structure to assignments, brackets,
// explicit and direct definitions, and control structures.

const NAME = /[A-Za-z][A-Za-z0-9_]*/;

// A body holds sentences and control structures, one after another. Two
// sentences only meet across a line break or a control word, so each sentence
// takes every word it can.
const statements = $ => repeat1(choice($._newline, $._statement));

module.exports = grammar({
  name: 'j',

  extras: $ => [/[ \t\r\f]+/, $.comment],

  externals: $ => [
    $._code_type,
    $._noun_type,
    $._noun_text,
    $._direct_noun_text,
    $._explicit_end,
    $._dyad_separator,
    $._for_prefix,
    $._goto_prefix,
    $._label_prefix,
    $._note,
    $._error_sentinel,
  ],

  rules: {
    source_file: $ => seq(optional($.shebang), optional(statements($))),

    // jconsole skips a first line such as #!/usr/bin/ijconsole.
    shebang: _ => token(prec(1, /#![^\n]*/)),

    _newline: _ => /\n/,

    comment: _ => token(prec(1, /NB\.[^\n]*/)),

    _statement: $ => choice(
      $._sentence,
      $.if_statement,
      $.while_statement,
      $.for_statement,
      $.select_statement,
      $.try_statement,
      $.assert_statement,
      $.return_statement,
      $.break_statement,
      $.continue_statement,
      $.throw_statement,
      $.goto_statement,
      $.label_statement,
      $.note,
    ),

    _sentence: $ => choice($.assignment, $.expression),

    expression: $ => prec.right(seq(repeat1($._word), optional($.assignment))),

    // a =: 1 assigns globally and a =. 1 locally. 'a b' =: 1 2 and
    // (names) =: 1 2 assign several names at once.
    assignment: $ => prec.right(seq(
      field('left', choice($.identifier, $.string, $.parenthesized_expression)),
      field('operator', choice('=:', '=.')),
      field('right', $._sentence),
    )),

    _word: $ => choice(
      $.identifier,
      $.primitive,
      $.number,
      $.string,
      $.parenthesized_expression,
      $.explicit_definition,
      $.explicit_noun,
      $.direct_definition,
      $.direct_noun,
    ),

    parenthesized_expression: $ => seq('(', optional($._sentence), ')'),

    // 3 : 0, verb define and the other forms read the lines that follow, up
    // to a line holding only ). A line holding only : splits the monadic
    // body from the dyadic one.
    explicit_definition: $ => seq(
      choice(
        seq(
          field('type', alias($._code_type, $.explicit_type)),
          choice(seq(':', $.number), 'define'),
        ),
        'define',
      ),
      optional(seq(
        field('monad', alias(statements($), $.body)),
        optional(seq(
          alias($._dyad_separator, ':'),
          field('dyad', optional(alias(statements($), $.body))),
        )),
      )),
      $._explicit_end,
    ),

    // 0 : 0 and noun define read the lines that follow as text.
    explicit_noun: $ => seq(
      field('type', alias($._noun_type, $.explicit_type)),
      choice(seq(':', $.number), 'define'),
      optional(field('text', alias($._noun_text, $.text))),
      $._explicit_end,
    ),

    // Note 'title' reads the lines that follow as text, as 0 : 0 does.
    note: $ => seq(
      alias($._note, 'Note'),
      optional(field('title', $._sentence)),
      optional(field('text', alias($._noun_text, $.text))),
      $._explicit_end,
    ),

    // {{ ... }}, with an optional type such as {{)m ... }}.
    direct_definition: $ => seq(
      '{{',
      optional(field('type', alias(token.immediate(/\)[mdvac*]/), $.direct_type))),
      optional(field('body', alias(statements($), $.body))),
      '}}',
    ),

    // {{)n ... }} is text.
    direct_noun: $ => seq(
      '{{',
      field('type', alias(token.immediate(')n'), $.direct_type)),
      optional(field('text', alias($._direct_noun_text, $.text))),
      '}}',
    ),

    block: $ => statements($),

    if_statement: $ => seq(
      'if.',
      optional(field('condition', $.block)),
      'do.',
      optional(field('body', $.block)),
      repeat($.elseif_clause),
      optional($.else_clause),
      'end.',
    ),

    elseif_clause: $ => seq(
      'elseif.',
      optional(field('condition', $.block)),
      'do.',
      optional(field('body', $.block)),
    ),

    else_clause: $ => seq('else.', optional(field('body', $.block))),

    while_statement: $ => seq(
      choice('while.', 'whilst.'),
      optional(field('condition', $.block)),
      'do.',
      optional(field('body', $.block)),
      'end.',
    ),

    // for_item. sets item to each item in turn, and item_index to its index.
    for_statement: $ => seq(
      choice(
        'for.',
        seq(
          alias($._for_prefix, 'for_'),
          field('name', alias(token.immediate(NAME), $.identifier)),
          token.immediate('.'),
        ),
      ),
      optional(field('items', $.block)),
      'do.',
      optional(field('body', $.block)),
      'end.',
    ),

    select_statement: $ => seq(
      'select.',
      optional(field('value', $.block)),
      repeat($.case_clause),
      'end.',
    ),

    case_clause: $ => seq(
      choice('case.', 'fcase.'),
      optional(field('value', $.block)),
      'do.',
      optional(field('body', $.block)),
    ),

    try_statement: $ => seq(
      'try.',
      optional(field('body', $.block)),
      repeat($.catch_clause),
      'end.',
    ),

    catch_clause: $ => seq(
      choice('catch.', 'catchd.', 'catcht.'),
      optional(field('body', $.block)),
    ),

    assert_statement: $ => prec.right(seq('assert.', optional($._sentence))),

    return_statement: _ => 'return.',

    break_statement: _ => 'break.',

    continue_statement: _ => 'continue.',

    throw_statement: _ => 'throw.',

    goto_statement: $ => seq(
      alias($._goto_prefix, 'goto_'),
      field('label', alias(token.immediate(NAME), $.identifier)),
      token.immediate('.'),
    ),

    label_statement: $ => seq(
      alias($._label_prefix, 'label_'),
      field('label', alias(token.immediate(NAME), $.identifier)),
      token.immediate('.'),
    ),

    // A name, which can name a locale: name_locale_ or name__object.
    identifier: _ => token(NAME),

    primitive: _ => token(choice(
      // Graphic primitives with any inflection, such as +/ ^: {:: and &.:
      /[=<>+*\-%^$~|.:,;#!\/\\\[\]{}"`@&?][.:]*/,
      // Primitives spelled with letters, such as i. a: p.. and F.:
      /[A-Za-z][A-Za-z0-9]*[.:]+/,
      // The constant verbs _9: to 9: and _:
      /_?[0-9]:/,
      '_:',
    )),

    // A number starts with a digit or _ and runs on through letters, digits,
    // _ and . as in 1e3, _2.5, 1j2, 1r3, 16bff, 2x, _ and _.
    number: _ => token(/[0-9_][0-9A-Za-z_.]*/),

    // '' inside a string stands for one quote.
    string: _ => token(/'([^'\n]|'')*'/),
  },
});
