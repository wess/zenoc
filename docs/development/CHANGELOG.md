# Changelog

All notable changes to Zenoc will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.0.1] - 2025-01-11

### Added
- Complete lexer with 100+ token types
- Modular parser architecture
- Full transpiler to C
- Automatic memory management
- Reference counting (Arc) with thread safety
- Defer statements for cleanup
- Ownership tracking (Own<T>)
- Linear types (Linear<T>)
- Region-based allocation
- Async/await with state machines
- Pattern-matching macros
- TypeScript-style imports
- String interpolation (`$"Hello {name}"`)
- Atom types for lightweight enums
- Generic functions and types
- Protocol system
- Union types with pattern matching
- Guard clauses for function overloading
- Jest/Vitest-style testing framework

### Changed
- Unified function syntax to `fn name():Type`
- Refactored parser from monolithic to modular design
- Improved type inference system
- Enhanced error handling

### Fixed
- Function body parsing issues
- Variable declaration type generation
- Lexer tokenization of type annotations
- Control flow statement parsing
- Duplicate return statement generation

## [0.1.0] - TBD

Initial release of Zenoc programming language.

### Features
- C transpilation
- Memory safety
- Modern syntax
- Zero-overhead abstractions
- Standard library
- Testing framework