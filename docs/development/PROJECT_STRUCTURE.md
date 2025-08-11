# Zenoc Project Structure

```
zenoc/
├── src/                      # Compiler source code
│   ├── ast/                  # AST node utilities
│   │   ├── nodes.c
│   │   └── nodes.h
│   ├── common/               # Common utilities
│   │   ├── common.c
│   │   └── common.h
│   ├── lexer/                # Tokenization
│   │   ├── lexer.c
│   │   └── lexer.h
│   ├── macros/               # Macro system
│   │   ├── macros.c
│   │   └── macros.h
│   ├── parser/               # Parsing (modular design)
│   │   ├── associated_types.c/h
│   │   ├── core.c/h          # Core parsing infrastructure
│   │   ├── expressions.c/h   # Expression parsing
│   │   ├── macro_parsing.c   # Macro parsing
│   │   ├── main.c            # Program structure
│   │   ├── parser.h          # Main parser interface
│   │   └── statements.h      # Statement declarations
│   ├── preprocessor/         # Preprocessing
│   │   ├── preprocessor.c
│   │   └── preprocessor.h
│   ├── test/                 # Test framework
│   │   ├── framework.c
│   │   └── framework.h
│   ├── transpiler/           # C code generation
│   │   ├── inference.c/h     # Type inference
│   │   ├── memory.c/h        # Memory management
│   │   └── transpiler.c/h    # Main transpiler
│   └── main.c                # Compiler entry point
│
├── std/                      # Standard library
│   ├── collections/          # Collection types
│   │   ├── array.zn
│   │   ├── index.zn
│   │   └── map.zn
│   ├── io/                   # I/O operations
│   │   ├── index.zn
│   │   ├── io.c
│   │   └── io.zn
│   ├── mem/                  # Memory utilities
│   │   └── mem.zn
│   ├── string/               # String operations
│   │   └── string.zn
│   ├── async.c/h             # Async runtime
│   ├── collections.h         # Collections header
│   ├── io.h                  # I/O header
│   ├── math.h                # Math operations
│   └── std.zn                # Standard library index
│
├── tests/                    # Test suite
│   ├── archive/              # Archived/old tests
│   ├── integration/          # Integration tests
│   │   ├── async_test.zn
│   │   ├── debug_void.zn
│   │   ├── macro_test.zn
│   │   ├── pattern_macro_test.zn
│   │   ├── simple_test.zn
│   │   ├── simplest_test.zn
│   │   ├── void_test.zn
│   │   └── with_return_type.zn
│   ├── memory/               # Memory management tests
│   │   ├── arc_test.zn
│   │   ├── linear_test.zn
│   │   ├── ownership_test.zn
│   │   ├── region_simple.zn
│   │   ├── region_test.zn
│   │   └── simple_defer_test.zn
│   ├── zeno-examples/        # Language feature tests
│   │   ├── advanced/         # Advanced features
│   │   ├── basic/            # Basic features
│   │   ├── modules/          # Module system
│   │   ├── optimization/     # Optimization tests
│   │   └── types/            # Type system
│   ├── framework.test.c      # Test framework tests
│   ├── integration.test.c    # Integration test runner
│   ├── math.test.zn          # Math library tests
│   ├── run_all_tests.c       # Test runner
│   └── README.md             # Test documentation
│
├── examples/                 # Example programs
│   ├── async/                # Async examples
│   │   └── async_example.zn
│   ├── language_features/    # Language demonstrations
│   │   ├── proposed_guards.zn
│   │   ├── showcase.zn
│   │   └── std_demo.zn
│   ├── macros/               # Macro examples
│   │   ├── macro_example.zn
│   │   └── pattern_macro_example.zn
│   ├── memory_management/    # Memory examples
│   │   ├── advanced_memory.zn
│   │   ├── hybrid_memory_demo.zn
│   │   ├── swift_vs_zeno_memory.zn
│   │   └── zero_gc_knowledge_demo.zn
│   └── README.md             # Examples documentation
│
├── docs/                     # Documentation
│   ├── ARCHITECTURE.md       # System architecture
│   ├── GETTING_STARTED.md    # Quick start guide
│   ├── LANGUAGE_REFERENCE.md # Language syntax reference
│   └── TESTING.md            # Testing guide
│
├── build/                    # Build output (gitignored)
│   ├── zeno                  # Compiler executable
│   └── *.c / *.o             # Generated files
│
├── .gitignore                # Git ignore rules
├── CHANGELOG.md              # Version history
├── CONTRIBUTING.md           # Contribution guide
├── LICENSE                   # MIT License
├── Makefile                  # Build configuration
├── README.md                 # Project overview
├── TODO.md                   # Development roadmap
├── llm.txt                   # LLM reference guide
└── PROJECT_STRUCTURE.md      # This file
```

## Directory Purposes

### `/src` - Compiler Implementation
Core compiler components implementing the lexer → parser → transpiler pipeline.

### `/std` - Standard Library
Runtime support and standard library modules, mixing C implementations with Zenoc interfaces.

### `/tests` - Test Suite
Comprehensive test coverage organized by feature area.

### `/examples` - Example Programs
Demonstration programs showcasing language features and best practices.

### `/docs` - Documentation
User and developer documentation.

### `/build` - Build Artifacts
Compiler output and generated files (not tracked in git).