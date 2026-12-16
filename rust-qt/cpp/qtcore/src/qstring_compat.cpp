// Compatibility shim — ensures the empty static wide char exists.
// Declared in QString.h as inline.
// 
// Includes the Qt-compatible QString header that delegates to the Rust backend.
// This file exists for potential future compat shims.

#include "QtCore/QString.h"

// The inline definitions in the header are sufficient.
// This file exists for potential future compat shims.
