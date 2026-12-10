#include "tree_sitter/parser.h"

#include <stdbool.h>
#include <string.h>

// The order matches `externals` in grammar.js.
enum TokenType {
  CODE_TYPE,
  NOUN_TYPE,
  NOUN_TEXT,
  DIRECT_NOUN_TEXT,
  EXPLICIT_END,
  DYAD_SEPARATOR,
  FOR_PREFIX,
  GOTO_PREFIX,
  LABEL_PREFIX,
  NOTE,
  ERROR_SENTINEL,
};

void *tree_sitter_j_external_scanner_create(void) { return NULL; }
void tree_sitter_j_external_scanner_destroy(void *payload) {}
unsigned tree_sitter_j_external_scanner_serialize(void *payload, char *buffer) { return 0; }
void tree_sitter_j_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {}

static void advance(TSLexer *lexer) { lexer->advance(lexer, false); }
static void skip(TSLexer *lexer) { lexer->advance(lexer, true); }

static bool is_blank(int32_t c) { return c == ' ' || c == '\t' || c == '\r' || c == '\f'; }
static bool is_letter(int32_t c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static bool is_digit(int32_t c) { return c >= '0' && c <= '9'; }
static bool is_name_char(int32_t c) { return is_letter(c) || is_digit(c) || c == '_'; }

static void skip_blanks(TSLexer *lexer) {
  while (is_blank(lexer->lookahead)) skip(lexer);
}

static void advance_blanks(TSLexer *lexer) {
  while (is_blank(lexer->lookahead)) advance(lexer);
}

static void advance_to_line_end(TSLexer *lexer) {
  while (lexer->lookahead != '\n' && !lexer->eof(lexer)) advance(lexer);
}

static bool at_line_end(TSLexer *lexer) { return lexer->lookahead == '\n' || lexer->eof(lexer); }

// After the blanks, the rest of the line is empty or a comment.
static bool rest_of_line_is_empty(TSLexer *lexer) {
  advance_blanks(lexer);
  if (lexer->lookahead == 'N') {
    advance(lexer);
    if (lexer->lookahead != 'B') return false;
    advance(lexer);
    if (lexer->lookahead != '.') return false;
    advance_to_line_end(lexer);
  }
  return at_line_end(lexer);
}

static bool advance_word(TSLexer *lexer, const char *word) {
  for (const char *c = word; *c; c++) {
    if (lexer->lookahead != *c) return false;
    advance(lexer);
  }
  return true;
}

// The type of an explicit definition, such as the 3 of `3 : 0` or the verb
// of `verb define`, is a type if the rest of the line is ` : 0` or ` define`.
static bool scan_type(TSLexer *lexer, const bool *valid_symbols) {
  char word[16];
  unsigned length = 0;
  if (is_digit(lexer->lookahead)) {
    while (is_digit(lexer->lookahead) && length < sizeof(word) - 1) {
      word[length++] = (char)lexer->lookahead;
      advance(lexer);
    }
  } else {
    while (is_letter(lexer->lookahead) && length < sizeof(word) - 1) {
      word[length++] = (char)lexer->lookahead;
      advance(lexer);
    }
  }
  if (length == 0 || is_name_char(lexer->lookahead) || lexer->lookahead == '.' || lexer->lookahead == ':') return false;
  word[length] = 0;

  bool noun = strcmp(word, "0") == 0 || strcmp(word, "noun") == 0;
  bool code = !noun && (is_digit(word[0]) || strcmp(word, "verb") == 0 || strcmp(word, "monad") == 0 ||
                        strcmp(word, "dyad") == 0 || strcmp(word, "adverb") == 0 ||
                        strcmp(word, "conjunction") == 0);
  if (noun ? !valid_symbols[NOUN_TYPE] : !(code && valid_symbols[CODE_TYPE])) return false;
  lexer->mark_end(lexer);

  if (!is_blank(lexer->lookahead)) return false;
  advance_blanks(lexer);
  if (lexer->lookahead == ':') {
    advance(lexer);
    advance_blanks(lexer);
    if (lexer->lookahead != '0') return false;
    advance(lexer);
  } else if (!advance_word(lexer, "define")) {
    return false;
  }
  if (is_name_char(lexer->lookahead) || lexer->lookahead == '.' || lexer->lookahead == ':') return false;
  if (!rest_of_line_is_empty(lexer)) return false;

  lexer->result_symbol = noun ? NOUN_TYPE : CODE_TYPE;
  return true;
}

// At the start of a line, the line holds only `)`. Leaves the lexer after
// the `)` and its blanks.
static bool advance_close_line(TSLexer *lexer) {
  advance_blanks(lexer);
  if (lexer->lookahead != ')') return false;
  advance(lexer);
  advance_blanks(lexer);
  return at_line_end(lexer);
}

// The end of an explicit definition takes in any blank lines before the `)`.
static bool scan_line_token(TSLexer *lexer, const bool *valid_symbols) {
  skip_blanks(lexer);
  if (lexer->lookahead != '\n') return false;
  advance(lexer);
  while (is_blank(lexer->lookahead) || lexer->lookahead == '\n') advance(lexer);

  if (lexer->lookahead == ')' && valid_symbols[EXPLICIT_END]) {
    advance(lexer);
    advance_blanks(lexer);
    if (!at_line_end(lexer)) return false;
    lexer->mark_end(lexer);
    lexer->result_symbol = EXPLICIT_END;
    return true;
  }
  if (lexer->lookahead == ':' && valid_symbols[DYAD_SEPARATOR]) {
    advance(lexer);
    advance_blanks(lexer);
    if (!at_line_end(lexer)) return false;
    lexer->mark_end(lexer);
    lexer->result_symbol = DYAD_SEPARATOR;
    return true;
  }
  return false;
}

// The lines after `0 : 0`, up to the line that holds only `)`. If there are
// none, this is the end of the definition.
static bool scan_noun_text(TSLexer *lexer) {
  skip_blanks(lexer);
  if (lexer->lookahead != '\n') return false;
  skip(lexer);

  bool has_text = false;
  bool first_line = true;
  lexer->result_symbol = NOUN_TEXT;
  for (;;) {
    if (lexer->eof(lexer)) return has_text;
    if (!first_line) {
      advance(lexer);
    }
    bool line_has_text = !first_line;
    if (advance_close_line(lexer)) {
      if (has_text) return true;
      lexer->mark_end(lexer);
      lexer->result_symbol = EXPLICIT_END;
      return true;
    }
    if (lexer->lookahead != '\n' || lexer->get_column(lexer) > 0) line_has_text = true;
    advance_to_line_end(lexer);
    if (line_has_text) {
      has_text = true;
      lexer->mark_end(lexer);
    }
    first_line = false;
  }
}

// The text of {{)n ... }}, up to the first }}.
static bool scan_direct_noun_text(TSLexer *lexer) {
  bool has_text = false;
  for (;;) {
    if (lexer->eof(lexer)) return false;
    if (lexer->lookahead == '}') {
      lexer->mark_end(lexer);
      advance(lexer);
      if (lexer->lookahead == '}') {
        lexer->result_symbol = DIRECT_NOUN_TEXT;
        return has_text;
      }
      has_text = true;
      continue;
    }
    advance(lexer);
    has_text = true;
  }
}

// for_name. goto_name. and label_name. are one word in J. The prefix is a
// token of its own, so that the name can be a node.
static bool scan_prefix(TSLexer *lexer, const bool *valid_symbols) {
  enum TokenType symbol;
  if (lexer->lookahead == 'f' && valid_symbols[FOR_PREFIX]) {
    if (!advance_word(lexer, "for_")) return false;
    symbol = FOR_PREFIX;
  } else if (lexer->lookahead == 'g' && valid_symbols[GOTO_PREFIX]) {
    if (!advance_word(lexer, "goto_")) return false;
    symbol = GOTO_PREFIX;
  } else if (lexer->lookahead == 'l' && valid_symbols[LABEL_PREFIX]) {
    if (!advance_word(lexer, "label_")) return false;
    symbol = LABEL_PREFIX;
  } else {
    return false;
  }
  lexer->mark_end(lexer);
  if (!is_letter(lexer->lookahead)) return false;
  while (is_name_char(lexer->lookahead)) advance(lexer);
  if (lexer->lookahead != '.') return false;
  advance(lexer);
  if (lexer->lookahead == '.' || lexer->lookahead == ':') return false;
  lexer->result_symbol = symbol;
  return true;
}

// Note is the standard library's verb that reads the lines that follow.
// Note =: ... names something else.
static bool scan_note(TSLexer *lexer) {
  if (!advance_word(lexer, "Note")) return false;
  if (!is_blank(lexer->lookahead) && !at_line_end(lexer)) return false;
  lexer->mark_end(lexer);
  advance_blanks(lexer);
  if (lexer->lookahead == '=') {
    advance(lexer);
    if (lexer->lookahead == '.' || lexer->lookahead == ':') return false;
  }
  lexer->result_symbol = NOTE;
  return true;
}

bool tree_sitter_j_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
  if (valid_symbols[ERROR_SENTINEL]) return false;

  if (valid_symbols[NOUN_TEXT]) return scan_noun_text(lexer);
  if (valid_symbols[DIRECT_NOUN_TEXT]) return scan_direct_noun_text(lexer);

  skip_blanks(lexer);
  if (lexer->lookahead == '\n') {
    if (valid_symbols[EXPLICIT_END] || valid_symbols[DYAD_SEPARATOR]) return scan_line_token(lexer, valid_symbols);
    return false;
  }
  if (lexer->eof(lexer)) return false;

  if (is_digit(lexer->lookahead) || lexer->lookahead == 'n' || lexer->lookahead == 'v' ||
      lexer->lookahead == 'm' || lexer->lookahead == 'd' || lexer->lookahead == 'a' || lexer->lookahead == 'c') {
    if (valid_symbols[CODE_TYPE] || valid_symbols[NOUN_TYPE]) return scan_type(lexer, valid_symbols);
    return false;
  }
  if (lexer->lookahead == 'N') {
    if (valid_symbols[NOTE]) return scan_note(lexer);
    return false;
  }
  if (valid_symbols[FOR_PREFIX] || valid_symbols[GOTO_PREFIX] || valid_symbols[LABEL_PREFIX]) {
    return scan_prefix(lexer, valid_symbols);
  }
  return false;
}
