# Zeno Test Suite

A comprehensive, organized test suite for the Zeno programming language featuring a Jest/Vitest-style testing framework.

## 🧪 Test Framework (Active)

The core testing infrastructure using modern Jest/Vitest-style patterns:

```
tests/
├── framework.test.c      # Tests the testing framework itself (8 tests)
├── integration.test.c    # End-to-end compiler tests (6 tests)  
├── run_all_tests.c       # Test suite runner and orchestrator
└── math.test.zn         # Jest-style Zeno test example
```

## 🚀 Running Tests

```bash
# Run all active tests
make test
# or
./build/zeno test

# Run framework demo
./build/zeno test --demo
```

**Current Status: ✅ ALL 14 TESTS PASSING**

## 📁 Zeno Language Examples

Organized examples of Zeno language features (for reference and manual testing):

### `/zeno-examples/basic/` - Core Language Features
- `test_math.zn` - Mathematical operations and expressions
- `memory_test.zn` - Automatic memory management demonstration
- `minimal_test.zn` - Minimal language constructs
- `simple_struct_test.zn` - Basic struct definitions

### `/zeno-examples/advanced/` - Advanced Features  
- `comprehensive_test.zn` - Complete language showcase
- `advanced_struct_test.zn` - Advanced struct features
- `control_flow_test.zn` - If/else, loops, pattern matching
- `generics_test.zn` - Generic functions and structs

### `/zeno-examples/types/` - Type System
- `union_test.zn` - Union types and tagged unions
- `type_alias_test.zn` - TypeScript-style type aliases
- `associated_types_test.zn` - Advanced type relationships
- `type_inference_test.zn` - Type inference capabilities

### `/zeno-examples/modules/` - Module System
- `import_test.zn` - Import statements and resolution
- `public_module_test.zn` - Public API definitions
- `re_export_test.zn` - Re-export mechanics (`pub import`)
- `advanced_modules_test.zn` - Complex module scenarios

### `/zeno-examples/optimization/` - Compiler Optimizations
- `optimization_demo.zn` - Dead code elimination & constant folding
- `optimization_test.zn` - Optimization verification
- `comprehensive_optimization_test.zn` - Full optimization suite

### `/archive/` - Historical Test Files
Legacy test files preserved for reference (23 files archived).

## 🎯 Test Results

```
Zeno Test Suite Runner
======================

✓ framework.test.c passed (8 tests)
✓ integration.test.c passed (6 tests)

Test Suite Summary:
Total test suites: 2
Passed: 2
🎉 All test suites passed!
```

### Framework Tests (8 tests)
- ✅ Basic math operations & assertions
- ✅ String handling & null pointer checks  
- ✅ Float operations with tolerance
- ✅ Lifecycle hooks (beforeEach/afterEach)
- ✅ Boolean assertions & edge cases

### Integration Tests (6 tests) 
- ✅ Compiler binary existence & functionality
- ✅ Zeno source compilation & execution
- ✅ CLI commands (help, version, error handling)
- ✅ Language feature compilation verification

## 🔧 Framework API

### Test Organization
```c
describe("Test Suite Name");
it("should do something", test_function);
```

### Assertions
```c
expect(condition);                          // Boolean assertion
expect_eq(expected, actual);                // Equality (int, string)
expect_eq_float(expected, actual, 0.001);   // Float with tolerance
expect_null(pointer);                       // Null check
expect_not_null(pointer);                   // Not-null check
```

### Lifecycle Hooks
```c
beforeEach(setup_function);    // Before each test
afterEach(cleanup_function);   // After each test
beforeAll(suite_setup);        // Before all tests  
afterAll(suite_cleanup);       // After all tests
```

## 📚 Documentation

- [`docs/TESTING.md`](../docs/TESTING.md) - Complete testing framework API reference
- [`README.md`](../README.md) - Main project documentation

## 🏗️ Adding Tests

1. Create `your_feature.test.c` in `/tests/`
2. Include: `#include "../src/test/framework.h"`
3. Write test functions with `describe()` and `it()`
4. Add to `test_files[]` array in `run_all_tests.c`
5. Run: `./build/zeno test`

## 🎨 Architecture

- **C Implementation**: Direct integration with compiler, no external dependencies
- **Jest/Vitest Style**: Familiar syntax for modern developers  
- **Colorized Output**: Professional test reporting with ANSI colors
- **Memory Safe**: Proper lifecycle management and cleanup
- **Scalable**: Easy to add new tests and test categories

---

**Clean, organized, and production-ready!** The test suite now focuses on essential functionality while preserving language examples for reference.