# Zenoc Programming Language

<div align="center">
  <h3>A modern systems language that transpiles to C with automatic memory management</h3>
  <p>
    <a href="#features">Features</a> •
    <a href="#quick-start">Quick Start</a> •
    <a href="#documentation">Documentation</a> •
    <a href="#examples">Examples</a> •
    <a href="#contributing">Contributing</a>
  </p>
</div>

## ✨ Features

### Core Language
- 🚀 **Zero-Overhead Abstractions** - Compiles to efficient C code
- 🛡️ **Memory Safety** - Automatic memory management without garbage collection
- 🔧 **C Compatibility** - Seamless interop with existing C libraries
- 📝 **Modern Syntax** - Clean, expressive syntax with type inference
- 🔀 **Pipe Operator** - Elixir-style data transformation with `|>` 
- 🎯 **Pattern Matching** - Powerful match expressions with atoms
- 🔄 **Async/Await** - Built-in concurrency with state machines

### Advanced Memory Management
- **Arc** - Thread-safe reference counting
- **Defer** - RAII-style automatic cleanup
- **Own<T>** - Move semantics and ownership tracking
- **Linear<T>** - Use-exactly-once semantics
- **Regions** - Bulk allocation/deallocation

### Developer Experience
- 🧪 **Built-in Testing** - Jest/Vitest-style testing framework
- 📦 **Module System** - TypeScript-style imports
- 🔍 **Type Inference** - Smart type deduction
- 💡 **Helpful Errors** - Clear error messages with suggestions
- ⚡ **Fast Compilation** - Optimized transpiler

## 🚀 Quick Start

### Installation

#### Option 1: Download Pre-built Binaries (Recommended)

Download the latest release for your platform:

- **macOS**: `zenoc-macos-x64.tar.gz` (Intel) or `zenoc-macos-arm64.tar.gz` (Apple Silicon)
- **Linux**: `zenoc-linux-x64.tar.gz` (x86_64) or `zenoc-linux-arm64.tar.gz` (ARM64)
- **Windows**: `zenoc-windows-x64.zip`

```bash
# Extract and install (example for Linux/macOS)
tar -xzf zenoc-linux-x64.tar.gz
sudo mv zeno /usr/local/bin/
```

#### Option 2: Build from Source

```bash
# Clone the repository
git clone https://github.com/wess/zenoc.git
cd zenoc

# Build the compiler
make

# Install (optional)
sudo make install
```

#### VS Code Extension

For the best development experience, install the VS Code extension:

1. Download `zenoc-*.vsix` from the [latest release](../../releases/latest)
2. In VS Code: `Ctrl+Shift+P` → "Extensions: Install from VSIX"
3. Select the downloaded `.vsix` file

### Your First Program

Create `hello.zn`:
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

### Pipe Operator Example

Experience the power of functional data transformation:

```zenoc
fn double(x: int) -> int { x * 2 }
fn add_ten(x: int) -> int { x + 10 }

fn main() {
    // Traditional nested calls: add_ten(double(5))
    let result1 = 5 |> double |> add_ten;
    println($"5 |> double |> add_ten = {result1}");  // 20
    
    // Data processing pipeline
    "  hello world  "
        |> trim
        |> to_uppercase  
        |> println;  // "HELLO WORLD"
}
```

### Advanced Example
```zenoc
import { println } from "std/io";

struct Point {
    x: f64,
    y: f64
}

extend Point {
    fn new(x: f64, y: f64) -> Point {
        Point { x, y }
    }
    
    fn distance(self) -> f64 {
        (self.x * self.x + self.y * self.y).sqrt()
    }
}

fn main() {
    const origin = Point::new(0.0, 0.0);
    const point = Point::new(3.0, 4.0);
    
    const dist = point.distance();
    println($"Distance from origin: {dist}");
    
    // Automatic memory management - no manual cleanup needed!
}
```

## Project Structure

```
zenoc/
├── src/           # Compiler source code
├── std/           # Standard library
├── examples/      # Example Zeno programs
├── build/         # Compiled output
└── Makefile       # Build configuration
```

## Example

```zeno
import { println } from "std/io";

fn main() -> int {
    const status = :ok;
    
    match status {
        :ok => println("Success!"),
        :error => println("Failed"),
        _ => println("Unknown")
    }
    
    return 0;
}
```

## Standard Library

- `std/io` - Input/output operations
- `std/collections` - Dynamic arrays, hash maps, sets
- `std/mem` - Memory management utilities
- `std/string` - String manipulation functions

## Memory Management

Zeno uses automatic memory management with zero configuration required:

- **Automatic allocation strategy selection**
- **Transparent cleanup insertion** 
- **No garbage collection pauses**
- **Deterministic resource management**

Developers write simple code and the compiler handles all memory management automatically.

## License

MIT

♥ [Sponsor this project](https://github.com/sponsors/wess)
