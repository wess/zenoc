# Release Checklist

## Pre-Release Verification

### Code Quality
- [ ] All tests passing (`./scripts/run_tests.sh`)
- [ ] No memory leaks (valgrind check)
- [ ] No compiler warnings with `-Wall -Wextra`
- [ ] Code formatted (`make format`)
- [ ] Static analysis clean (cppcheck, clang-tidy)

### Documentation
- [ ] README.md updated with latest features
- [ ] CHANGELOG.md updated with version changes
- [ ] API documentation complete
- [ ] Examples working and documented
- [ ] Installation instructions tested

### Testing
- [ ] Integration tests passing
- [ ] Regression tests passing
- [ ] Performance benchmarks acceptable
- [ ] Tested on Linux
- [ ] Tested on macOS
- [ ] Tested on Windows (MinGW)

### Build System
- [ ] `make` builds successfully
- [ ] `make install` works correctly
- [ ] `make test` runs all tests
- [ ] Binary size acceptable
- [ ] No debug symbols in release build

## Release Process

### 1. Version Bump
```bash
# Update version in VERSION file
echo "0.1.0" > VERSION

# The version will be automatically used in:
# - src/main.c (via Makefile define)
# - Compiler output (--version flag)

# Also update manually:
# - CHANGELOG.md (new version section)
# - README.md (if needed)
```

### 2. Create Release Branch
```bash
git checkout -b release/v0.1.0
git commit -am "Prepare release v0.1.0"
```

### 3. Build Release Binaries
```bash
# Linux
make clean && make CFLAGS="-O3 -DNDEBUG"
tar -czf zenoc-v0.1.0-linux-x64.tar.gz build/zeno README.md LICENSE

# macOS
make clean && make CFLAGS="-O3 -DNDEBUG"
tar -czf zenoc-v0.1.0-macos-x64.tar.gz build/zeno README.md LICENSE

# Windows (using MinGW)
make clean && make CC=x86_64-w64-mingw32-gcc
zip zenoc-v0.1.0-windows-x64.zip build/zeno.exe README.md LICENSE
```

### 4. Test Release Binaries
```bash
# Extract and test each binary
tar -xzf zenoc-v0.1.0-linux-x64.tar.gz
./build/zeno --version
./build/zeno build examples/language_features/showcase.zn
```

### 5. Create Git Tag
```bash
git tag -a v0.1.0 -m "Release version 0.1.0"
git push origin v0.1.0
```

### 6. Create GitHub Release
1. Go to GitHub releases page
2. Click "Create a new release"
3. Select the tag `v0.1.0`
4. Title: "Zenoc v0.1.0"
5. Copy release notes from CHANGELOG.md
6. Upload binary archives
7. Mark as pre-release if alpha/beta
8. Publish release

### 7. Post-Release
- [ ] Announce on social media
- [ ] Update website/documentation
- [ ] Create blog post about release
- [ ] Notify early adopters
- [ ] Monitor issue tracker for bugs

## Release Notes Template

```markdown
# Zenoc v0.1.0

## Highlights
- First public release of Zenoc programming language
- Complete lexer, parser, and transpiler
- Automatic memory management without GC
- [Key feature 1]
- [Key feature 2]

## What's New
- Feature: [Description]
- Feature: [Description]
- Enhancement: [Description]

## Bug Fixes
- Fixed: [Description] (#issue)
- Fixed: [Description] (#issue)

## Breaking Changes
- [If any]

## Installation

### Linux/macOS
```bash
tar -xzf zenoc-v0.1.0-[platform].tar.gz
sudo cp build/zeno /usr/local/bin/
```

### Windows
```bash
unzip zenoc-v0.1.0-windows-x64.zip
# Add to PATH
```

## Getting Started
```zenoc
fn main() {
    println("Hello, Zenoc!");
}
```

Compile and run:
```bash
zeno build hello.zn
./build/hello
```

## Contributors
Thanks to all contributors who made this release possible!

## What's Next
- [Upcoming feature 1]
- [Upcoming feature 2]
- Performance improvements
- Better error messages

Report issues: https://github.com/yourusername/zenoc/issues
```

## Version Numbering

Follow Semantic Versioning (SemVer):
- MAJOR.MINOR.PATCH (e.g., 1.2.3)
- MAJOR: Breaking changes
- MINOR: New features (backward compatible)
- PATCH: Bug fixes (backward compatible)

Pre-release versions:
- Alpha: 0.1.0-alpha.1
- Beta: 0.1.0-beta.1
- Release Candidate: 0.1.0-rc.1

## Security Checklist
- [ ] No hardcoded credentials
- [ ] No sensitive information in logs
- [ ] Input validation in place
- [ ] Buffer overflow protection
- [ ] Generated C code is safe

## Platform-Specific Notes

### Linux
- Test on Ubuntu LTS, Fedora, Arch
- Ensure glibc compatibility
- Check for required libraries

### macOS
- Test on latest macOS version
- Sign binary if possible
- Check for Homebrew formula

### Windows
- Test on Windows 10/11
- Provide both MinGW and MSVC builds
- Consider Windows Defender warnings