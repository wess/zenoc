# Zenoc Examples

This directory contains practical examples demonstrating Zenoc's features and capabilities.

## 📁 Directory Structure

### 🌐 Networking (`networking/`)
Real-world networking applications:

- **`tcp_echo_server.zn`** - Multi-threaded TCP echo server with graceful shutdown
- **Features**: Async/await, concurrent connection handling, signal handling

### 🕸️ Web Development (`web/`)
HTTP servers and web applications:

- **`http_server.zn`** - Full-featured HTTP web server with routing
- **Features**: HTTP parsing, routing system, JSON APIs, HTML responses

### 🛠️ CLI Tools (`cli_tools/`)
Command-line utilities:

- **`file_watcher.zn`** - Monitor file changes and execute commands
  - Features: File system watching, debouncing, command execution
- **`json_formatter.zn`** - Pretty-print and validate JSON files
  - Features: JSON parsing, formatting options, validation

### 📊 Data Processing (`data_processing/`)
Data analysis and processing tools:

- **`log_analyzer.zn`** - Parse and analyze log files with pattern matching
  - Features: Regex parsing, statistical analysis, error pattern detection

### 🧠 Language Features (`language_features/`)
Language demonstrations:

- **`showcase.zn`** - Comprehensive overview of all language features
- **`std_demo.zn`** - Standard library usage examples
- **`proposed_guards.zn`** - Guard clause examples

### 💾 Memory Management (`memory_management/`)
Advanced memory features:

- **`advanced_memory.zn`** - Arc, Own<T>, Linear<T>, Regions
- **`hybrid_memory_demo.zn`** - Mixed memory strategies
- **`zero_gc_knowledge_demo.zn`** - No manual memory management needed
- **`swift_vs_zeno_memory.zn`** - Comparison with Swift's approach

### ⚡ Async Programming (`async/`)
Concurrency and async examples:

- **`async_example.zn`** - Async/await patterns and task spawning

### 🔧 Macros (`macros/`)
Macro system demonstrations:

- **`macro_example.zn`** - Basic macro definitions
- **`pattern_macro_example.zn`** - Advanced pattern matching macros

## 🚀 Running Examples

### Prerequisites
```bash
# Build Zenoc compiler
make

# Ensure it's working
./build/zeno --version
```

### Running Individual Examples

#### TCP Echo Server
```bash
# Compile and run
./build/zeno build examples/networking/tcp_echo_server.zn
./build/tcp_echo_server

# Test with telnet
telnet localhost 8080
```

#### HTTP Web Server
```bash
# Compile and run
./build/zeno build examples/web/http_server.zn
./build/http_server

# Open in browser
open http://localhost:3000
```

#### File Watcher
```bash
# Compile
./build/zeno build examples/cli_tools/file_watcher.zn

# Watch current directory and run tests on changes
./build/file_watcher . -- 'echo "File changed: {file}"'
```

#### JSON Formatter
```bash
# Compile
./build/zeno build examples/cli_tools/json_formatter.zn

# Format JSON from stdin
echo '{"name":"John","age":30}' | ./build/json_formatter
```

#### Log Analyzer
```bash
# Compile
./build/zeno build examples/data_processing/log_analyzer.zn

# Analyze a log file
./build/log_analyzer /var/log/system.log
```

## 📖 Learning Path

### 1. Start Here (`language_features/showcase.zn`)
Get an overview of all language features in one comprehensive example.

### 2. Memory Management (`memory_management/`)
Learn Zenoc's unique approach to memory safety without garbage collection.

### 3. Async Programming (`async/async_example.zn`)
Understand how async/await works in Zenoc.

### 4. Real Applications
- **Networking**: Build servers and clients
- **Web Development**: Create HTTP APIs and services
- **CLI Tools**: Make command-line utilities
- **Data Processing**: Parse and analyze data

### 5. Advanced Features (`macros/`)
Explore the macro system for code generation.