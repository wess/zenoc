# Installing the Zenoc VS Code Extension

## Option 1: Package and Install Locally (Recommended)

1. Install dependencies:
   ```bash
   cd plugins/vscode
   npm install
   ```

2. Compile the extension:
   ```bash
   npm run compile
   ```

3. Package the extension:
   ```bash
   npm run package
   ```
   This creates a `zenoc-0.0.1.vsix` file.

4. Install in VS Code:
   - Open VS Code
   - Press `Ctrl+Shift+P` (or `Cmd+Shift+P` on Mac)
   - Type "Extensions: Install from VSIX"
   - Select the `zenoc-0.0.1.vsix` file

## Option 2: Development Mode

For development and testing:

1. Open VS Code
2. Open the `plugins/vscode` folder
3. Press `F5` to launch a new Extension Development Host window
4. The extension will be active in the new window

## Using the Extension

Once installed:

1. Open or create a `.zn` file
2. The extension will provide:
   - Syntax highlighting
   - Code snippets (type prefixes like `fn`, `main`, `struct`)
   - Build commands via Command Palette (`Ctrl+Shift+P`)

## Configuration

Set the compiler path in VS Code settings:
```json
{
  "zenoc.compilerPath": "/path/to/your/zeno/compiler"
}
```