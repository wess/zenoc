# Getting Started with Zenoc

## Installation

### Prerequisites
- C compiler (gcc, clang, or MSVC)
- Make (for building from source)
- Git (for cloning the repository)

### Building from Source

```bash
# Clone the repository
git clone https://github.com/yourusername/zenoc.git
cd zenoc

# Build the compiler
make

# Verify installation
./build/zeno --version
```

## Your First Zenoc Program

### 1. Create a Hello World Program

Create a file named `hello.zn`:

```zenoc
fn main() {
    println("Hello, World!");
}
```

### 2. Compile the Program

```bash
./build/zeno build hello.zn
```

This generates:
- `build/hello.c` - The transpiled C code
- `build/hello` - The executable binary

### 3. Run the Program

```bash
./build/hello
```

Output:
```
Hello, World!
```

## Project Structure

### Recommended Layout
```
my_project/
├── src/
│   ├── main.zn           # Entry point
│   ├── lib.zn            # Library code
│   └── utils/
│       └── helpers.zn    # Utility modules
├── tests/
│   └── test_main.zn      # Test files
├── examples/
│   └── demo.zn           # Example code
├── docs/
│   └── README.md         # Documentation
└── Makefile              # Build configuration
```

## Core Concepts

### 1. Variables and Types
```zenoc
// Constants (immutable)
const PI = 3.14159;
const name: string = "Alice";

// Mutable variables
let counter = 0;
let temperature: f64 = 98.6;
```

### 2. Functions
```zenoc
fn add(x: int, y: int) -> int {
    x + y
}

fn greet(name: string) {
    println($"Hello, {name}!");
}
```

### 3. Control Flow
```zenoc
// If expressions
const category = if age < 18 {
    "minor"
} else {
    "adult"
};

// Loops
for i in 0..10 {
    println($"Count: {i}");
}
```

### 4. Data Structures
```zenoc
// Struct definition
struct Point {
    x: f64,
    y: f64
}

// Creating instances
const origin = Point { x: 0.0, y: 0.0 };
```

### 5. Error Handling with Atoms
```zenoc
fn validate_age(age: int) -> atom {
    if age >= 0 && age <= 150 {
        :ok
    } else {
        :error
    }
}

// Usage
if validate_age(25) == :ok {
    println("Valid age");
}
```

## Importing Standard Library

```zenoc
import { println, print } from "std/io";
import { Array, Map } from "std/collections";

fn main() {
    let mut numbers = Array::new();
    numbers.push(1);
    numbers.push(2);
    numbers.push(3);
    
    for num in numbers {
        println($"Number: {num}");
    }
}
```

## Memory Management

Zenoc handles memory automatically:

```zenoc
fn process_data() {
    // Stack allocated
    let x = 42;
    let point = Point { x: 1.0, y: 2.0 };
    
    // Heap allocated (automatic)
    let message = "Hello, World!";
    let array = Array::new();
    
    // Automatic cleanup at scope exit
}  // All memory freed here
```

## Next Steps

1. **Explore Examples**: Check the `examples/` directory for more complex programs
2. **Read the Language Reference**: See `docs/LANGUAGE_REFERENCE.md` for detailed syntax
3. **Try Advanced Features**: Experiment with async/await, generics, and macros
4. **Build Something**: Start with a small project to get familiar with the language

## Common Commands

```bash
# Build a file
./build/zeno build src/main.zn

# Build with optimizations
./build/zeno build -O src/main.zn

# Run tests
./build/zeno test

# Generate C header for a module
./build/zeno header src/mymodule.zn

# Initialize a new project
./build/zeno init my_project
```

## Getting Help

- **Documentation**: Check the `docs/` directory
- **Examples**: Browse `examples/` for working code
- **Issues**: Report bugs or request features on GitHub