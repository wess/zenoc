"use strict";
Object.defineProperty(exports, "__esModule", { value: true });
exports.deactivate = exports.activate = void 0;
const vscode = require("vscode");
const path = require("path");
const child_process_1 = require("child_process");
let outputChannel;
let diagnosticCollection;
function activate(context) {
    console.log('Zenoc extension is now active!');
    // Create output channel
    outputChannel = vscode.window.createOutputChannel('Zenoc');
    // Create diagnostic collection
    diagnosticCollection = vscode.languages.createDiagnosticCollection('zenoc');
    context.subscriptions.push(diagnosticCollection);
    // Register commands
    context.subscriptions.push(vscode.commands.registerCommand('zenoc.build', buildCurrentFile), vscode.commands.registerCommand('zenoc.run', buildAndRunCurrentFile), vscode.commands.registerCommand('zenoc.checkSyntax', checkSyntax));
    // Register document save listener for auto-build
    context.subscriptions.push(vscode.workspace.onDidSaveTextDocument((document) => {
        if (document.languageId === 'zenoc') {
            const config = vscode.workspace.getConfiguration('zenoc');
            if (config.get('buildOnSave')) {
                buildFile(document.fileName, false);
            }
        }
    }));
    // Register hover provider
    context.subscriptions.push(vscode.languages.registerHoverProvider('zenoc', {
        provideHover(document, position) {
            return provideHoverInfo(document, position);
        }
    }));
    // Register completion provider
    context.subscriptions.push(vscode.languages.registerCompletionItemProvider('zenoc', {
        provideCompletionItems() {
            return provideCompletions();
        }
    }, '.'));
}
exports.activate = activate;
function deactivate() {
    if (outputChannel) {
        outputChannel.dispose();
    }
}
exports.deactivate = deactivate;
async function buildCurrentFile() {
    const editor = vscode.window.activeTextEditor;
    if (!editor || editor.document.languageId !== 'zenoc') {
        vscode.window.showErrorMessage('No Zenoc file is currently open');
        return;
    }
    await buildFile(editor.document.fileName, true);
}
async function buildAndRunCurrentFile() {
    const editor = vscode.window.activeTextEditor;
    if (!editor || editor.document.languageId !== 'zenoc') {
        vscode.window.showErrorMessage('No Zenoc file is currently open');
        return;
    }
    const success = await buildFile(editor.document.fileName, true);
    if (success) {
        runFile(editor.document.fileName);
    }
}
async function checkSyntax() {
    const editor = vscode.window.activeTextEditor;
    if (!editor || editor.document.languageId !== 'zenoc') {
        vscode.window.showErrorMessage('No Zenoc file is currently open');
        return;
    }
    const fileName = editor.document.fileName;
    const config = vscode.workspace.getConfiguration('zenoc');
    const compilerPath = config.get('compilerPath') || 'zeno';
    outputChannel.clear();
    outputChannel.show();
    outputChannel.appendLine(`Checking syntax: ${fileName}`);
    const process = (0, child_process_1.spawn)(compilerPath, ['check', fileName]);
    let stderr = '';
    process.stderr.on('data', (data) => {
        stderr += data.toString();
    });
    process.on('close', (code) => {
        if (code === 0) {
            outputChannel.appendLine('✓ Syntax check passed');
            vscode.window.showInformationMessage('Zenoc: Syntax check passed');
            diagnosticCollection.clear();
        }
        else {
            outputChannel.appendLine('✗ Syntax errors found');
            parseDiagnostics(stderr, fileName);
        }
    });
}
async function buildFile(fileName, showOutput) {
    const config = vscode.workspace.getConfiguration('zenoc');
    const compilerPath = config.get('compilerPath') || 'zeno';
    if (showOutput) {
        outputChannel.clear();
        outputChannel.show();
    }
    outputChannel.appendLine(`Building: ${fileName}`);
    return new Promise((resolve) => {
        const process = (0, child_process_1.spawn)(compilerPath, ['build', fileName]);
        let stderr = '';
        process.stdout.on('data', (data) => {
            outputChannel.append(data.toString());
        });
        process.stderr.on('data', (data) => {
            stderr += data.toString();
            outputChannel.append(data.toString());
        });
        process.on('close', (code) => {
            if (code === 0) {
                outputChannel.appendLine('\n✓ Build successful');
                if (showOutput) {
                    vscode.window.showInformationMessage('Zenoc: Build successful');
                }
                diagnosticCollection.clear();
                resolve(true);
            }
            else {
                outputChannel.appendLine('\n✗ Build failed');
                if (showOutput) {
                    vscode.window.showErrorMessage('Zenoc: Build failed');
                }
                parseDiagnostics(stderr, fileName);
                resolve(false);
            }
        });
    });
}
function runFile(fileName) {
    const baseName = path.basename(fileName, '.zn');
    const dirName = path.dirname(fileName);
    const execPath = path.join(dirName, 'build', baseName);
    outputChannel.appendLine(`\nRunning: ${execPath}`);
    outputChannel.appendLine('─'.repeat(40));
    const terminal = vscode.window.createTerminal('Zenoc Run');
    terminal.show();
    terminal.sendText(execPath);
}
function parseDiagnostics(output, fileName) {
    const diagnostics = [];
    const lines = output.split('\n');
    // Pattern: filename:line:column: severity: message
    const pattern = /^(.+):(\d+):(\d+):\s*(error|warning|note):\s*(.+)$/;
    for (const line of lines) {
        const match = pattern.exec(line);
        if (match) {
            const [, , lineStr, columnStr, severity, message] = match;
            const lineNumber = parseInt(lineStr) - 1;
            const columnNumber = parseInt(columnStr) - 1;
            const range = new vscode.Range(lineNumber, columnNumber, lineNumber, columnNumber + 1);
            const diagnosticSeverity = severity === 'error'
                ? vscode.DiagnosticSeverity.Error
                : severity === 'warning'
                    ? vscode.DiagnosticSeverity.Warning
                    : vscode.DiagnosticSeverity.Information;
            const diagnostic = new vscode.Diagnostic(range, message, diagnosticSeverity);
            diagnostics.push(diagnostic);
        }
    }
    if (diagnostics.length > 0) {
        const uri = vscode.Uri.file(fileName);
        diagnosticCollection.set(uri, diagnostics);
    }
}
function provideHoverInfo(document, position) {
    const wordRange = document.getWordRangeAtPosition(position);
    if (!wordRange) {
        return undefined;
    }
    const word = document.getText(wordRange);
    // Provide hover info for keywords and built-in types
    const hoverInfo = {
        'fn': 'Function declaration\n\n`fn name(params) -> ReturnType { ... }`',
        'struct': 'Structure declaration\n\n`struct Name { field: Type }`',
        'enum': 'Enumeration declaration\n\n`enum Name { Variant1, Variant2(Type) }`',
        'let': 'Mutable variable binding\n\n`let name = value;`',
        'const': 'Immutable constant\n\n`const NAME = value;`',
        'Arc': 'Atomic Reference Counting\n\nThread-safe reference-counted pointer',
        'defer': 'Defer statement\n\nExecutes code at scope exit in LIFO order',
        'Own': 'Ownership type\n\nUnique ownership with move semantics',
        'Linear': 'Linear type\n\nMust be used exactly once',
        'region': 'Region allocation\n\nBulk allocation/deallocation block',
        'match': 'Pattern matching\n\n`match expr { pattern => result }`',
        'async': 'Asynchronous function\n\n`async fn name() { ... }`',
        'await': 'Await async operation\n\n`result = operation.await;`',
        '|>': 'Pipe operator\n\nPasses left-hand value as first argument to right-hand function\n\n`"Hello" |> println` → `println("Hello")`'
    };
    const info = hoverInfo[word];
    if (info) {
        const markdown = new vscode.MarkdownString(info);
        return new vscode.Hover(markdown, wordRange);
    }
    return undefined;
}
function provideCompletions() {
    const completions = [];
    // Keywords
    const keywords = [
        'fn', 'struct', 'enum', 'union', 'trait', 'protocol', 'impl', 'extend',
        'let', 'const', 'mut', 'pub', 'static', 'extern',
        'if', 'else', 'match', 'for', 'while', 'loop', 'break', 'continue', 'return',
        'import', 'from', 'as', 'export', 'mod', 'module',
        'async', 'await', 'spawn', 'defer',
        'move', 'owned', 'linear', 'consume', 'region'
    ];
    for (const keyword of keywords) {
        const item = new vscode.CompletionItem(keyword, vscode.CompletionItemKind.Keyword);
        completions.push(item);
    }
    // Built-in types
    const types = [
        'int', 'i8', 'i16', 'i32', 'i64',
        'u8', 'u16', 'u32', 'u64',
        'f32', 'f64',
        'bool', 'char', 'string', 'atom',
        'Arc', 'Own', 'Linear', 'Box', 'Option', 'Result'
    ];
    for (const type of types) {
        const item = new vscode.CompletionItem(type, vscode.CompletionItemKind.Class);
        completions.push(item);
    }
    // Common functions
    const functions = [
        { name: 'println', snippet: 'println("${1:message}");' },
        { name: 'print', snippet: 'print("${1:message}");' },
        { name: 'assert', snippet: 'assert(${1:condition});' },
        { name: 'assert_eq', snippet: 'assert_eq(${1:actual}, ${2:expected});' }
    ];
    for (const func of functions) {
        const item = new vscode.CompletionItem(func.name, vscode.CompletionItemKind.Function);
        item.insertText = new vscode.SnippetString(func.snippet);
        completions.push(item);
    }
    return completions;
}
//# sourceMappingURL=extension.js.map