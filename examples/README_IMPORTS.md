# Zeno Import and Re-Export System

## Import Syntax

### Basic Import
```zeno
import { function1, function2 } from "module";
```

### Namespace Import  
```zeno
import * as utils from "utilities";
```

### Default Import
```zeno
import MyClass from "mymodule";
```

## Re-Export Syntax ✅

### Public Re-Export (Re-export from this module)
```zeno
pub import { println, print } from "std/io";
pub import { Array, HashMap } from "std/collections";
```

### Mixed Import/Re-Export
```zeno
// Private - only available in this file
import { internal_helper } from "internal";

// Public - re-exported to consumers of this module
pub import { process_data } from "processor";
pub import { 
    transform,
    validate,
    serialize 
} from "data_utils";
```

## Use Cases

### Library Index Files
```zeno
// std/std.zn - Main standard library entry point
pub import { println, print, File } from "std/io";
pub import { Array, HashMap, HashSet } from "std/collections";
pub import { alloc, free, Box, Arc } from "std/mem";
```

### Module Facades
```zeno
// api/mod.zn - Public API facade
pub import { UserService } from "api/users";
pub import { AuthService } from "api/auth";
pub import { DataService } from "api/data";

// Private implementation details
import { DatabasePool } from "internal/db";
import { Logger } from "internal/logging";
```

### Conditional Re-exports
```zeno
// platform/mod.zn
#[cfg(unix)]
pub import { UnixFileSystem } from "platform/unix";

#[cfg(windows)] 
pub import { WindowsFileSystem } from "platform/windows";

// Common interface re-exported regardless of platform
pub import { FileSystem } from "platform/common";
```

## Implementation Status

✅ **Parser Support**: `pub import` syntax is parsed correctly
✅ **AST Representation**: Public imports are marked in AST  
✅ **Transpiler Awareness**: Distinguishes public vs private imports
🚧 **Module System**: Full module resolution pending
🚧 **Symbol Resolution**: Cross-module symbol lookup pending

## Current Behavior

When you write:
```zeno
pub import { println } from "std/io";
```

The compiler:
1. ✅ Parses the `pub import` syntax
2. ✅ Marks the import as public in the AST
3. ✅ Generates appropriate C comments/declarations
4. 🚧 Full module linking is not yet implemented

This foundation supports implementing a complete module system with proper re-export semantics.