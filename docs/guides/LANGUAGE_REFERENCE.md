# Zenoc Language Reference

## Table of Contents
1. [Variables and Constants](#variables-and-constants)
2. [Data Types](#data-types)
3. [Functions](#functions)
4. [Pipe Operator](#pipe-operator)
5. [Control Flow](#control-flow)
6. [Data Structures](#data-structures)
7. [Memory Management](#memory-management)
8. [Modules and Imports](#modules-and-imports)
9. [Error Handling](#error-handling)
10. [Async Programming](#async-programming)
11. [Macros](#macros)

## Variables and Constants

```zenoc
const PI = 3.14159;           // Immutable, inferred type
const MAX: int = 100;         // Immutable with type annotation
let counter = 0;              // Mutable variable
let mut name = "Alice";       // Explicitly mutable
```

## Data Types

### Primitive Types
- **Integers**: `int`, `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64`
- **Floating Point**: `f32`, `f64`
- **Boolean**: `bool`
- **Character**: `char`
- **String**: `string`
- **Atom**: `:ok`, `:error`, `:nil` (lightweight enums)

### Type Annotations
```zenoc
let age: int = 25;
let price: f64 = 19.99;
let status: atom = :ok;
```

## Functions

### Basic Functions
```zenoc
fn add(x: int, y: int) -> int {
    x + y  // Expression return
}

fn greet(name: string) -> string {
    return $"Hello, {name}!";  // Explicit return
}
```

### Generic Functions
```zenoc
fn identity<T>(value: T) -> T {
    value
}
```

### Async Functions
```zenoc
async fn fetch_data(url: string) -> Result<string, string> {
    // Async operations
    await http_get(url)
}
```

## Pipe Operator

The pipe operator `|>` provides a clean way to chain function calls by passing the left-hand value as the first argument to the right-hand function.

### Basic Pipe Operations
```zenoc
// Instead of nested calls: add_one(double(5))
let result = 5 |> double |> add_one;

// Equivalent to: println(greet("World"))
"World" |> greet |> println;

// Transform data through multiple steps
data 
    |> parse
    |> validate  
    |> process
    |> save;
```

### Pipe with Function Calls
```zenoc
// Pipe into function with additional arguments
// a |> f(b, c) becomes f(a, b, c)
"text" |> substring(0, 4) |> to_uppercase;

// Multiple transformations
numbers
    |> filter(is_even)
    |> map(double)
    |> reduce(add, 0);
```

### Real-World Examples
```zenoc
// HTTP request pipeline
fn process_request(url: string) -> string {
    url
        |> fetch
        |> parse_json
        |> validate_data
        |> transform
        |> serialize
}

// File processing
fn process_file(path: string) {
    path
        |> read_file
        |> parse_lines  
        |> filter_comments
        |> count_words
        |> print_stats;
}
```

## Control Flow

### If Expressions
```zenoc
const result = if x > 0 {
    "positive"
} else if x < 0 {
    "negative"
} else {
    "zero"
};
```

### Match Expressions
```zenoc
match status {
    :ok => println("Success"),
    :error => println("Failed"),
    _ => println("Unknown")
}
```

### Loops
```zenoc
// For loops
for i in 0..10 { }          // Range
for item in array { }        // Iterator

// While loops
while condition {
    // Loop body
}
```

## Data Structures

### Structs
```zenoc
struct Person {
    name: string,
    age: int,
    email: string
}

// With methods
extend Person {
    fn new(name: string, age: int) -> Person {
        Person { name, age, email: "" }
    }
    
    fn greet(self) {
        println($"Hi, I'm {self.name}");
    }
}
```

### Enums
```zenoc
enum Status {
    Pending,
    InProgress(string),
    Completed { result: string, time: i64 }
}
```

### Unions
```zenoc
union Value {
    Int(i32),
    Float(f64),
    String(string)
}
```

## Memory Management

### Automatic Management
```zenoc
// Stack allocated
let x = 42;
let point = Point { x: 1.0, y: 2.0 };

// Heap allocated (automatic)
let name = "Alice";
let array = Array::new();
```

### Advanced Features
```zenoc
// Reference counting
let shared = Arc::new(data);
let clone = shared.clone();

// Defer cleanup
defer file.close();

// Ownership
let owned = Own::new(resource);
let moved = move owned;

// Linear types
linear struct FileHandle { }
let file = FileHandle::open("data.txt");
consume file;  // Must use exactly once

// Region allocation
region my_region {
    // All allocations in region
    let data = region_alloc(1024);
}  // Bulk deallocation
```

## Modules and Imports

### Import Styles
```zenoc
// Named imports
import { println, print } from "std/io";

// Namespace import
import * as Math from "std/math";

// Default import
import calculate from "./utils";

// Re-exports
pub import { Array, Map } from "std/collections";
```

### Module Definition
```zenoc
mod geometry {
    pub struct Circle {
        radius: f64
    }
    
    pub fn area(c: Circle) -> f64 {
        3.14159 * c.radius * c.radius
    }
}
```

## Error Handling

### Result Type
```zenoc
fn divide(a: f64, b: f64) -> Result<f64, string> {
    if b == 0.0 {
        Err("Division by zero")
    } else {
        Ok(a / b)
    }
}
```

### Option Type
```zenoc
fn find_user(id: int) -> Option<User> {
    if user_exists(id) {
        Some(user)
    } else {
        None
    }
}
```

### Atom-based Status
```zenoc
fn validate(input: string) -> atom {
    if input.len() > 0 {
        :ok
    } else {
        :error
    }
}
```

## Async Programming

```zenoc
async fn main() {
    // Concurrent execution
    let task1 = spawn(async_operation1());
    let task2 = spawn(async_operation2());
    
    // Await results
    let result1 = await task1;
    let result2 = await task2;
}
```

## Macros

### Pattern-Matching Macros
```zenoc
@define vec {
    () => { Array::new() },
    ($elem:expr) => { 
        let mut temp = Array::new();
        temp.push($elem);
        temp
    },
    ($($elem:expr),*) => {
        let mut temp = Array::new();
        $(temp.push($elem);)*
        temp
    }
}

// Usage
let empty = vec!();
let single = vec!(42);
let multiple = vec!(1, 2, 3, 4, 5);
```

## String Interpolation

```zenoc
let name = "Alice";
let age = 30;
let message = $"Hello, {name}! You are {age} years old.";
let calculation = $"2 + 2 = {2 + 2}";
```

## Atoms

Atoms are compile-time constants that are memory-efficient:
```zenoc
const status = :ok;
const error = :not_found;
const state = :initializing;

if status == :ok {
    println("Operation successful");
}
```