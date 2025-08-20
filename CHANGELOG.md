# Changelog

## [0.1.0] - 2025-08-20

### Added
- 🚀 Pipe operator (`|>`) for functional data transformation
- 📝 VS Code extension with complete syntax highlighting
- 🔧 Multi-platform builds (macOS, Linux, Windows)

### Changed  
- Updated language reference documentation
- Improved transpiler with pipe operator support

### Fixed
- Various parser improvements
- Memory management enhancements



All notable changes to Zenoc will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- 🚀 **Pipe operator (`|>`)** - Elixir-style functional data transformation
- 📝 **VS Code extension** with complete syntax highlighting and development tools
- 🔧 **Multi-platform builds** - Native binaries for macOS, Linux, and Windows
- 📚 **Comprehensive documentation** - Language reference with pipe operator examples
- ⚡ **GitHub Actions CI/CD** - Automated building, testing, and releases

### Pipe Operator Features
- Left-associative chaining: `a |> f |> g |> h`
- Function calls with arguments: `value |> func(arg1, arg2)`
- Clean data transformation pipelines
- Full transpilation to efficient C function calls

### VS Code Extension Features  
- Syntax highlighting for all Zenoc constructs
- Code snippets for common patterns
- Pipe operator auto-completion and formatting
- Build and run commands integration
- Hover documentation for keywords and operators

### Development Tools
- Automated testing with pipe operator validation
- Multi-platform GitHub Actions workflows
- Release automation with binary packaging
- Code quality checks and analysis

### Documentation
- Updated language reference with pipe operator section
- Real-world examples in showcase files
- Complete installation and usage guides
- Development and contribution documentation

## [0.0.1] - 2025-01-11

### Initial Release
- Core Zenoc compiler implementation
- Basic language features (functions, structs, enums)
- Memory management primitives (Arc, Own, Linear, regions)
- TypeScript-style imports
- Pattern matching and async/await
- Macro system
- C transpilation target

---

## Release Types

- 🚀 **Features** - New functionality
- 🐛 **Bug Fixes** - Corrections to existing functionality  
- 📝 **Documentation** - Changes to documentation only
- 🔧 **Tools** - Changes to development tools
- ⚡ **Performance** - Performance improvements
- 💥 **Breaking** - Breaking changes (major versions)

## Links

- [Language Reference](docs/guides/LANGUAGE_REFERENCE.md)
- [GitHub Repository](https://github.com/wess/zenoc)
- [VS Code Marketplace](https://marketplace.visualstudio.com/items?itemName=zenoc.zenoc) (coming soon)
- [Release Process](docs/development/RELEASE_PROCESS.md)