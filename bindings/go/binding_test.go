package tree_sitter_j_test

import (
	"testing"

	tree_sitter "github.com/tree-sitter/go-tree-sitter"
	tree_sitter_j "github.com/exercism/tree-sitter-j/bindings/go"
)

func TestCanLoadGrammar(t *testing.T) {
	language := tree_sitter.NewLanguage(tree_sitter_j.Language())
	if language == nil {
		t.Errorf("Error loading J grammar")
	}
}
