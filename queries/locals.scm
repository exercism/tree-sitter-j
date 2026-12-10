; A script holds the global names. An explicit or direct definition holds
; the local names assigned with =.
(source_file) @local.scope
(explicit_definition) @local.scope
(direct_definition) @local.scope

(assignment
  left: (identifier) @local.definition)
(for_statement
  name: (identifier) @local.definition)

(identifier) @local.reference
