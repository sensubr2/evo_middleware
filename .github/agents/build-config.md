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

## Mocking Strategy for L2 Tests

**Mock External Dependencies Only:**
- Other components (e.g., Core_4_0, HAL interfaces)
- OS/Hardware interfaces
- External services

**Do NOT Mock Internal Component Functions:**
- Component's own implementation files
- Internal helper functions
- Internal data structures

**Example (storage_util):**
```cpp
// Mocks directory structure:
// evo_tools/mocks/storage_util/storage_utilCommonMock.cpp
// → Contains mocks for Core_4_0, HAL dependencies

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
# CORRECT: Only external dependency mocks
set(MOCK_FILES
    ${MOCK_BASE}/core_4_0/core_4_0CommonMock.cpp
    ${MOCK_BASE}/core_4_0/Client_CfgCommonMock.cpp
    ${MOCK_BASE}/AppEngine/AppEngineClientdefMock.cpp
)
# Do NOT include: ${MOCK_BASE}/storage_util/storage_utilCommonMock.cpp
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
- [ ] Build directories are NOT checked into git
- [ ] No .gitignore files created in test directories
- [ ] NVRAM initialized with 0xFF (if applicable)
- [ ] Missing header dependencies defined (if needed)
- [ ] All tests compile without warnings
- [ ] All tests link successfully
- [ ] All tests execute without crashes
