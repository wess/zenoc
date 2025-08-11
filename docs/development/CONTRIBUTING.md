# Contributing to Zenoc

Thank you for your interest in contributing to Zenoc! This guide will help you get started.

## Code of Conduct

Be respectful, inclusive, and constructive in all interactions.

## How to Contribute

### Reporting Issues

1. Check existing issues to avoid duplicates
2. Use issue templates when available
3. Provide clear reproduction steps
4. Include system information (OS, compiler version)

### Submitting Pull Requests

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/your-feature`
3. Make your changes
4. Add tests for new functionality
5. Ensure all tests pass: `make test`
6. Commit with clear messages
7. Push and create a pull request

## Development Setup

### Prerequisites
- C compiler (gcc 9+ or clang 10+)
- Make
- Git

### Building
```bash
git clone https://github.com/yourusername/zenoc.git
cd zenoc
make
```

### Running Tests
```bash
make test
```

## Project Structure

```
zenoc/
├── src/
│   ├── lexer/          # Tokenization
│   ├── parser/         # AST generation
│   ├── transpiler/     # C code generation
│   ├── ast/            # AST utilities
│   └── test/           # Test framework
├── std/                # Standard library
├── tests/              # Test files
├── examples/           # Example programs
└── docs/               # Documentation
```

## Coding Standards

### C Code Style
- Use 4 spaces for indentation
- Follow K&R style for braces
- Keep functions under 50 lines
- Add comments for complex logic
- Use descriptive variable names

### Zenoc Code Style
- Use `const` for immutables, `let` for mutables
- Prefer functional style over imperative
- Use atoms for simple status codes
- Keep functions focused and small

### Commit Messages
- Use present tense: "Add feature" not "Added feature"
- Keep first line under 50 characters
- Add detailed description if needed
- Reference issues: "Fix #123"

## Testing

### Writing Tests
```zenoc
// tests/feature_test.zn
import { test, expect } from "std/test";

test("feature should work", {
    const result = my_function(input);
    expect(result).toBe(expected);
});
```

### Test Categories
- `tests/integration/` - End-to-end tests
- `tests/memory/` - Memory management tests
- `tests/zeno-examples/` - Language feature tests

## Documentation

- Update docs for new features
- Add examples for complex functionality
- Keep README.md current
- Document breaking changes

## Areas Needing Help

### High Priority
- Memory pool implementation
- Weak reference support
- Better error messages
- LSP implementation

### Medium Priority
- Package manager design
- Cross-compilation support
- Debugger integration
- Performance optimizations

### Low Priority
- Additional standard library modules
- More example programs
- Documentation improvements
- Test coverage expansion

## Release Process

1. Update version in `src/main.c`
2. Update CHANGELOG.md
3. Run full test suite
4. Create release branch
5. Tag release: `git tag v0.x.x`
6. Build release binaries
7. Create GitHub release

## Questions?

- Open a discussion on GitHub
- Check existing documentation
- Review similar projects for patterns

Thank you for contributing to Zenoc!