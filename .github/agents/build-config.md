# L2 Test Build Configuration Guide

This document defines the build configuration requirements for L2 component-level tests in the evo_middleware repository.

## Build Configuration Files

L2 tests require proper build configuration:

**src.mk:** Lists all component source files (all real component files, not mocked)
**include.mk:** Specifies include directories for component and dependencies
**defines.mk:** Feature flags and compilation options
**CMakeLists.txt:** May include runtime header generation for stubs

## Critical Build Rules

1. **NEVER check in build folders** - Build folders are automatically ignored by repository-level .gitignore
2. **Do NOT create/check in .gitignore files in component test directories** - These are not needed and should not be committed
3. **Do NOT include component's own mock** in CMakeLists.txt when compiling real source files (causes multiple definition errors)
4. **Include all component source files** in src.mk for true L2 component-level testing
5. **Mock only external dependencies** (Core APIs, HAL, other components) in CMakeLists.txt
6. **ALWAYS use `evo_tools/L2Mocks/` for L2 mock files** - L2 tests must refer to mocks from `evo_tools/L2Mocks/` only. **NEVER** reference or add mocks to `evo_tools/mocks/` for L2 tests.

## Mocking Strategy for L2 Tests

**Mock External Dependencies Only:**
- Other components (e.g., Core_4_0, HAL interfaces)
- OS/Hardware interfaces
- External services

**Do NOT Mock Internal Component Functions:**
- Component's own implementation files
- Internal helper functions
- Internal data structures

### L2 Mock File Location (MANDATORY)

- ✅ **L2 mock files MUST be placed in `evo_tools/L2Mocks/`**
- ❌ **NEVER place L2 mock files in `evo_tools/mocks/`**
- ❌ **NEVER reference mock files from `evo_tools/mocks/` in L2 tests**

This applies to **both** existing and new L2 tests:
- **Existing L2 tests:** Ensure all mock references point to `evo_tools/L2Mocks/`, not `evo_tools/mocks/`
- **New L2 tests:** Add all new mock files to `evo_tools/L2Mocks/` only

**Example (storage_util):**
```cpp
// ✅ CORRECT - L2 mock directory structure:
// evo_tools/L2Mocks/storage_util/storage_utilCommonMock.cpp
// → Contains mocks for Core_4_0, HAL dependencies

// ❌ WRONG - Do NOT use:
// evo_tools/mocks/storage_util/storage_utilCommonMock.cpp

// Component source files compiled:
// src.mk includes all component files:
// - storage_api.c (API layer - REAL)
// - nvram_tlv.c (NVRAM layer - REAL)
// - nvmap.c (mapper layer - REAL)
// - etc. (all REAL implementation)
```

## Example CMakeLists.txt

**storage_util example:**
```cmake
# CORRECT: Only external dependency mocks, sourced from evo_tools/L2Mocks/
set(L2_MOCK_BASE ${PROJECT_ROOT}/evo_tools/L2Mocks)
set(MOCK_FILES
    ${L2_MOCK_BASE}/core_4_0/core_4_0CommonMock.cpp
    ${L2_MOCK_BASE}/core_4_0/Client_CfgCommonMock.cpp
    ${L2_MOCK_BASE}/AppEngine/AppEngineClientdefMock.cpp
)
# Do NOT include: ${L2_MOCK_BASE}/storage_util/storage_utilCommonMock.cpp
# Do NOT use evo_tools/mocks/ path for L2 tests
```

**Key Points:**
- `MOCK_FILES` should include only external dependency mocks
- Never include the component's own mock file
- All component source files are compiled as real code via src.mk

## Component-Specific Considerations

### NVRAM Initialization
- Initialize NVRAM memory with `0xFF` (not `0x00`) to simulate real STB behavior
- Example: `memset(g_test_nvram_memory, 0xFF, TEST_NVRAM_SIZE);`

### Header Dependencies
- Component headers may have complex project-specific dependencies
- Define missing constants/types in test file before including component headers if needed
- Example: Define `EPGE_*` constants, `XPROGHANDLE` typedef if not available in test environment

## Build System Files

### src.mk
Lists all component source files that should be compiled with real implementation:

```makefile
# Example src.mk
SRC_FILES := \
    $(COMPONENT_DIR)/storage_api.c \
    $(COMPONENT_DIR)/nvram_tlv.c \
    $(COMPONENT_DIR)/nvmap.c \
    $(COMPONENT_DIR)/storage_internal.c
```

**Critical:** Include ALL component source files for complete L2 component-level testing.

### include.mk
Specifies include directories:

```makefile
# Example include.mk
INCLUDE_DIRS := \
    $(COMPONENT_DIR)/include \
    $(PROJECT_ROOT)/core_4_0/include \
    $(PROJECT_ROOT)/hal/include
```

### defines.mk
Feature flags and compilation options:

```makefile
# Example defines.mk
DEFINES := \
    -DENABLE_FEATURE_X \
    -DTEST_MODE \
    -DNVRAM_SIZE=4096
```

## Common Build Issues and Solutions

### Issue 1: Multiple Definition Errors
**Symptom:** Linker errors about multiple definitions of component functions

**Cause:** Component's own mock file included in CMakeLists.txt

**Solution:** Remove component's own mock from MOCK_FILES in CMakeLists.txt

### Issue 2: Missing Source Files
**Symptom:** Undefined references to component internal functions

**Cause:** Not all component source files listed in src.mk

**Solution:** Include ALL component source files in src.mk

### Issue 3: Wrong NVRAM Behavior
**Symptom:** Tests fail with unexpected NVRAM data

**Cause:** NVRAM initialized with 0x00 instead of 0xFF

**Solution:** Use `memset(nvram, 0xFF, size)` to match real STB behavior

### Issue 4: Header Dependency Issues
**Symptom:** Compilation errors about missing types/constants

**Cause:** Component headers depend on project-specific definitions not available in test environment

**Solution:** Define missing constants/types in test file before including component headers

## Build Verification Checklist

Before submitting PR, verify:
- [ ] src.mk includes all component source files
- [ ] include.mk has all necessary include paths
- [ ] defines.mk has required feature flags
- [ ] CMakeLists.txt includes only external dependency mocks
- [ ] CMakeLists.txt does NOT include component's own mock
- [ ] All mock files are in `evo_tools/L2Mocks/` (NOT `evo_tools/mocks/`)
- [ ] CMakeLists.txt references mocks from `evo_tools/L2Mocks/` only
- [ ] Build directories are NOT checked into git
- [ ] No .gitignore files created in test directories
- [ ] NVRAM initialized with 0xFF (if applicable)
- [ ] Missing header dependencies defined (if needed)
- [ ] All tests compile without warnings
- [ ] All tests link successfully
- [ ] All tests execute without crashes
