# Zeno Programming Language

A modern superset of C with memory safety, simplified syntax, and zero-overhead abstractions.

## Features

- **Memory Safety**: Automatic memory management without garbage collection
- **C Compatibility**: Seamless interop with existing C code
- **Modern Syntax**: Clean, expressive syntax with type inference
- **Zero Overhead**: Compiles to efficient C code
- **Pattern Matching**: Rust/Elixir-style match expressions with atoms
- **Guard Clauses**: Function overloading with type predicates

## Quick Start

```bash
# Build the compiler
make

# Compile a Zeno file
./build/zeno build examples/language_features/showcase.zn

# Run the compiled program
./build/showcase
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