# Zenoc VS Code Extension

This extension provides syntax highlighting, snippets, and development tools for the Zenoc programming language.

## Features

- **Syntax Highlighting**: Full syntax highlighting for Zenoc code with support for:
  - Keywords (fn, struct, enum, etc.)
  - Types (int, string, Arc, Own, Linear, etc.)
  - Comments, strings, and atoms
  - Memory management keywords
  - Async/await syntax
  - Pattern matching
  - Pipe operator `|>` for data flow

- **Code Snippets**: Pre-built snippets for common patterns:
  - Function declarations
  - Struct definitions
  - Async functions
  - Memory management patterns
  - Test functions

- **Build Integration**: Commands to build and run Zenoc files directly from VS Code

- **Language Support**: 
  - Auto-closing brackets and quotes
  - Smart indentation
  - Comment toggling
  - Hover information for keywords

## Usage

### Building and Running Code

- **Ctrl+Shift+P** → "Zenoc: Build Current File" - Build the current .zn file
- **Ctrl+Shift+P** → "Zenoc: Build and Run Current File" - Build and run the current file
- **Ctrl+Shift+P** → "Zenoc: Check Syntax" - Check syntax without building

### Snippets

Type the following prefixes and press Tab:

- `main` - Create a main function
- `fn` - Create a function
- `struct` - Create a struct
- `enum` - Create an enum
- `async` - Create an async function
- `defer` - Create a defer statement
- `arc` - Create Arc reference counted value
- `match` - Create a match expression
- `pipe` - Create pipe operation (`value |> function`)
- `pipec` - Create pipe chain with multiple steps
- `printpipe` - Pipe value to println

## Configuration

The extension can be configured through VS Code settings:

- `zenoc.compilerPath` - Path to the Zenoc compiler (default: "zeno")
- `zenoc.buildOnSave` - Automatically build on save (default: false)
- `zenoc.enableLinting` - Enable/disable linting (default: true)

## Installation

This extension is designed to be packaged and installed in VS Code. To build and install:

1. Install dependencies: `npm install`
2. Compile: `npm run compile`
3. Package: `npm run package`
4. Install the generated .vsix file in VS Code

## Requirements

- VS Code 1.74.0 or higher
- Zenoc compiler installed and available in PATH (or configured via settings)