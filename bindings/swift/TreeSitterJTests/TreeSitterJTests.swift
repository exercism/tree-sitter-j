import XCTest
import SwiftTreeSitter
import TreeSitterJ

final class TreeSitterJTests: XCTestCase {
    func testCanLoadGrammar() throws {
        let parser = Parser()
        let language = Language(language: tree_sitter_j())
        XCTAssertNoThrow(try parser.setLanguage(language),
                         "Error loading J grammar")
    }
}
