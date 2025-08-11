# Zenoc Architecture

## Overview
Zenoc is a transpiler that converts Zenoc source code to C, providing memory safety and modern language features while maintaining C's performance.

## Compiler Pipeline

### 1. Lexer (`src/lexer/`)
- **Purpose**: Tokenizes source code into lexical tokens
- **Key Files**:
  - `lexer.c/h`: Core tokenization logic
- **Token Types**: 100+ tokens including keywords, operators, literals, and special constructs

### 2. Preprocessor (`src/preprocessor/`)
- **Purpose**: Handles macro expansion and conditional compilation
- **Key Files**:
  - `preprocessor.c/h`: Macro processing and expansion

### 3. Parser (`src/parser/`)
- **Purpose**: Builds Abstract Syntax Tree (AST) from tokens
- **Modular Design**:
  - `core.c/h`: Token management and basic parsing infrastructure
  - `expressions.c/h`: Expression parsing (binary ops, calls, literals)
  - `main.c`: Program structure and function parsing
  - `macro_parsing.c`: Macro definition and call parsing
  - `associated_types.c/h`: Associated type handling for protocols
  - `statements.h`: Statement parsing declarations

### 4. AST (`src/ast/`)
- **Purpose**: Node creation and manipulation utilities
- **Key Files**:
  - `nodes.c/h`: AST node factory functions

### 5. Transpiler (`src/transpiler/`)
- **Purpose**: Generates C code from AST
- **Components**:
  - `transpiler.c/h`: Main code generation logic
  - `memory.c/h`: Automatic memory management insertion
  - `inference.c/h`: Type inference and checking

### 6. Runtime Support (`std/`)
- **C Headers**: Direct C integration (`io.h`, `math.h`, `collections.h`)
- **C Implementation**: Runtime support (`io.c`, `async.c`)
- **Zenoc Modules**: Standard library written in Zenoc

## Memory Management Strategy

### Automatic Allocation
- Stack allocation for primitives and small structs
- Heap allocation for strings and dynamic data
- Region-based allocation for bulk operations

### Advanced Features
1. **Arc**: Reference counting with atomic operations
2. **Defer**: RAII-style cleanup
3. **Own<T>**: Move semantics
4. **Linear<T>**: Use-exactly-once semantics
5. **Region blocks**: Bulk allocation/deallocation

## Type System

### Core Types
- Primitives: `int`, `i8-i64`, `u8-u64`, `f32`, `f64`, `bool`, `char`
- Compounds: `string`, arrays, structs, enums, unions
- Special: `atom` (lightweight enums)

### Advanced Types
- Generics with `<T>` syntax
- Protocols (trait-like interfaces)
- Associated types
- Tagged unions for Result/Option

## Module System
- File-based module resolution
- TypeScript-style imports
- Public/private visibility
- Re-export capabilities

## Async Runtime
- State machine transformation
- Event loop based on epoll/kqueue
- Future-based task scheduling
- Compiler-generated context preservation