# Release Process

This document describes how to create and publish releases for Zenoc.

## Quick Release

Use the automated script:

```bash
./scripts/create_release.sh 0.1.0
```

This will:
1. ✅ Update VERSION file
2. ✅ Build and test the compiler 
3. ✅ Test pipe operator functionality
4. ✅ Build VS Code extension
5. ✅ Update CHANGELOG.md
6. ✅ Create git tag and push
7. ✅ Trigger GitHub Actions for multi-platform builds

## Manual Release Process

### 1. Prepare Release

```bash
# Ensure you're on main branch with clean working directory
git checkout main
git pull origin main
git status  # should be clean

# Update version
echo "0.1.0" > VERSION

# Test build
make clean && make

# Test pipe operator
echo 'fn main() { 5 |> println; }' > test.zn
./build/zeno build test.zn
grep -q "println(5)" build/test.c && echo "✓ Pipe works"
```

### 2. Build VS Code Extension

```bash
cd plugins/vscode
npm ci
npm run compile  
npm run package
# Creates zenoc-0.0.1.vsix
cd ../..
```

### 3. Create Release Tag

```bash
git add VERSION
git commit -m "🚀 Release v0.1.0"
git tag -a v0.1.0 -m "Release 0.1.0 - Pipe operator support"
git push origin main
git push origin v0.1.0
```

### 4. Monitor GitHub Actions

After pushing the tag, GitHub Actions will:

- ✅ **Build for multiple platforms:**
  - macOS x64 + ARM64  
  - Linux x64 + ARM64
  - Windows x64
  
- ✅ **Package VS Code extension**

- ✅ **Create GitHub release with:**
  - Compiled binaries for all platforms
  - VS Code extension (.vsix file)
  - Release notes
  - Documentation links

### 5. Publish Release

1. Go to [GitHub Releases](../../releases)
2. Find the draft release
3. Review release notes and assets
4. Edit if needed
5. Click "Publish release"

## GitHub Actions Workflows

### Release Workflow (`.github/workflows/release.yml`)

**Triggered by:** Git tags matching `v*` (e.g., `v0.1.0`)

**Builds:**
- `zenoc-macos-x64.tar.gz` - macOS Intel
- `zenoc-macos-arm64.tar.gz` - macOS Apple Silicon  
- `zenoc-linux-x64.tar.gz` - Linux x86_64
- `zenoc-linux-arm64.tar.gz` - Linux ARM64
- `zenoc-windows-x64.zip` - Windows x86_64
- `zenoc-0.0.1.vsix` - VS Code extension

### CI Workflow (`.github/workflows/ci.yml`)

**Triggered by:** Push to main/develop, Pull requests

**Features:**
- Multi-platform testing
- Pipe operator validation
- VS Code extension building
- Code quality checks

## Manual Trigger

You can also trigger a release manually:

1. Go to GitHub Actions tab
2. Select "Build and Release" workflow  
3. Click "Run workflow"
4. Enter tag name (e.g., `v0.1.0-beta`)
5. Run workflow

## Release Assets

Each release includes:

### Compiler Binaries
- Pre-built for major platforms
- Statically linked when possible
- Include version information

### VS Code Extension
- Complete syntax highlighting
- Pipe operator support
- Code snippets and commands
- Ready to install with `code --install-extension zenoc-*.vsix`

### Documentation  
- README.md with installation instructions
- Complete language reference
- Examples and tutorials

## Versioning

We follow [Semantic Versioning](https://semver.org/):

- **Major** (1.0.0): Breaking changes
- **Minor** (0.1.0): New features, backwards compatible
- **Patch** (0.0.1): Bug fixes, backwards compatible

### Pre-release versions:
- `0.1.0-alpha` - Alpha release
- `0.1.0-beta` - Beta release  
- `0.1.0-rc.1` - Release candidate

## Troubleshooting

### Build Fails
- Check GitHub Actions logs
- Verify all platforms build successfully locally first
- Ensure no compilation errors in pipe operator tests

### VS Code Extension Issues  
- Test extension locally: `npm run package` in `plugins/vscode/`
- Verify `package.json` version matches release
- Check TypeScript compilation errors

### Release Not Created
- Ensure tag follows `v*` pattern (e.g., `v0.1.0`)
- Check GitHub Actions permissions
- Verify `GITHUB_TOKEN` has release permissions

## Post-Release

1. 🎉 Announce release on social media
2. 📝 Update documentation with new features  
3. 🔄 Plan next release milestone
4. 🐛 Monitor issues for bugs in new release

---

For questions about the release process, check the [GitHub Actions documentation](https://docs.github.com/en/actions) or create an issue.