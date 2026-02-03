# L2 Test Coding Style Guide

This document defines the coding standards and style guidelines for L2 component-level tests in the evo_middleware repository.

## Test Structure

**Test Fixture:**
```cpp
class ComponentNameComponentTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize test data
        // Note: Component code is real, not mocked
        memset(&test_data, 0, sizeof(test_data));
    }
    
    void TearDown() override {
        // Clean up if needed
    }
    
    // Test data members
    ComponentDataStruct test_data;
};
```

**Note:** L2 tests typically use `::testing::Test` base class (not `EvoBaseFixture`) as they test real component integration rather than heavily mocked units.

## Test Case Naming

**Format:** `<positive|negative>_<APIFunction>_<TestScenario>`

**Naming Convention:**
- **positive_** prefix: Tests that validate successful execution paths, valid inputs, expected behavior
- **negative_** prefix: Tests that validate error handling, invalid inputs, failure scenarios
- No prefix: Utility tests (e.g., structure size validation) that don't fit positive/negative categories

**Examples:**
```cpp
// Negative tests (error cases)
TEST_F(ComponentTest, negative_STORAGE_API_GetHDSettings_NullPointer)
TEST_F(ComponentTest, negative_STORAGE_API_GetHDSettings_BackendReadError)
TEST_F(ComponentTest, negative_STORAGE_API_GetHDSettings_NVRAMRequestFailure)

// Positive tests (success cases)
TEST_F(ComponentTest, positive_STORAGE_API_GetHDSettings_ValidNVRAMData)
TEST_F(ComponentTest, positive_STORAGE_API_GetHDSettings_MultipleConsecutiveCalls)
TEST_F(ComponentTest, positive_STORAGE_API_GetHDSettings_DataRetrieval)

// Utility tests (no prefix)
TEST_F(ComponentTest, STORAGE_API_GetHDSettings_StructureSize)
```

## Mock Setup and Test Assertions Best Practices

**Mock Setup Pattern:**
- Use `EXPECT_CALL` (not `ON_CALL`) in each individual test case
- Avoid helper functions like `SetupMocks()` in `SetUp()` method
- Each test should explicitly define its own mock expectations for clarity and independence

**Example (CORRECT):**
```cpp
TEST_F(StorageUtilComponentTest, positive_STORAGE_API_GetHDSettings_ValidNVRAMData)
{
    /* Arrange - Define mocks in the test itself */
    EXPECT_CALL(*_core_4_0_mock, APIRequestNVRAM(_)).WillOnce(Return(OK));
    EXPECT_CALL(*_core_4_0_mock, APIGetNVRAMSize(_)).WillOnce(Return(OK));
    EXPECT_CALL(*_core_4_0_mock, APIReadNVRAM(_, _, _)).WillOnce(Return(OK));
    
    NVRAM_HD_SETTINGS settings;
    memset(&settings, 0, sizeof(settings));
    
    /* Act */
    STATUS ret = STORAGE_API_GetHDSettings(&settings);
    
    /* Assert - Use specific expected value */
    EXPECT_EQ(ret, OK);
}
```

**Example (INCORRECT - Avoid):**
```cpp
// DON'T DO THIS: SetUp() with ON_CALL
void SetUp() override {
    ON_CALL(*_core_4_0_mock, APIRequestNVRAM(_)).WillByDefault(Return(OK));
    // ... more ON_CALLs
}
```

**Test Assertion Best Practices:**
1. **Use EXPECT_EQ with specific expected values** (not EXPECT_NE or multiple OR conditions)
2. **Compare against exact return codes**, not against each other
3. **Each assertion should validate a single expected outcome**

**Examples (CORRECT):**
```cpp
// Good: Specific expected value
EXPECT_EQ(ret, ILLEGAL_PARAMETER);
EXPECT_EQ(ret, ERROR);
EXPECT_EQ(ret, OK);

// Good: Compare each against expected value
EXPECT_EQ(ret1, OK);
EXPECT_EQ(ret2, OK);
```

**Examples (INCORRECT - Avoid):**
```cpp
// Bad: Multiple OR conditions
EXPECT_TRUE(ret == OK || ret == ERROR || ret == EMPTY);

// Bad: Using EXPECT_NE
EXPECT_NE(ret, OK);  // Should use EXPECT_EQ(ret, ERROR)

// Bad: Comparing results against each other
EXPECT_EQ(ret1, ret2);  // Should compare each against expected value
```

## Test Documentation

**Header Description (Required):**
Each test must have a Doxygen-style comment block with:
- `@Test Case Number`: Sequential test case number
- `@Test Case Name`: Descriptive name following naming convention (e.g., APIFunction_ScenarioTestPositive/Negative)
- `@brief`: One-line summary of what the test validates
- `@details`: Detailed description of the test purpose and what it verifies
- `@param[in]`: Input parameters being tested (or "None")
- `@param[out]`: Expected output/side effects (or "None")
- `@return`: Expected return value

**Comment Format:**
- Use Doxygen-style comments (`/** */`) for test case headers
- Use inline comments (`/* Arrange */`, `/* Act */`, `/* Assert */`) for test structure
- Number test cases sequentially (1, 2, 3, ...)
- **CRITICAL**: All variable declarations must be at the beginning of the test function

**Example (Doxygen-style format):**
```cpp
/**
 * @Test Case Number: 1
 * @Test Case Name: STORAGE_API_GetHDSettings_NullPointerTestNegative
 * @brief: Test STORAGE_API_GetHDSettings with NULL pointer parameter
 * @details: Verify that function returns ILLEGAL_PARAMETER when
 *           NULL pointer is passed as parameter. This tests the API
 *           parameter validation layer before attempting NVRAM access.
 * @param[in]    : NULL pointer for settings parameter
 * @param[out]   : None
 * @return       : ILLEGAL_PARAMETER
 **/
TEST_F(StorageUtilComponentTest, negative_STORAGE_API_GetHDSettings_NullPointer)
{
    STATUS ret;
    
    /* Arrange - Ensure no NVRAM read is attempted for ILLEGAL_PARAMETER cases */
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    
    /* Act */
    ret = STORAGE_API_GetHDSettings(NULL);
    
    /* Assert */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}
```

**IMPORTANT Guidelines from PR Reviews:**
1. **Variable Declarations**: ALL variable declarations (including `STATUS ret`) must be at the beginning of the test function, not in the Act section
2. **ILLEGAL_PARAMETER Tests**: For all tests expecting ILLEGAL_PARAMETER, add `EXPECT_CALL(...).Times(0)` to verify no backend operations are attempted
3. **Consistent Format**: Apply Doxygen-style headers to ALL test cases in the file for consistency

## Critical L2 Test Requirements - PR Review Learnings

**These requirements are derived from actual PR reviews and MUST be followed to avoid rework:**

### Code Style Requirements:
1. **Doxygen-Style Headers (MANDATORY):**
   - ALL test cases must use Doxygen-style comment headers (`/** */`)
   - Include all required fields: `@Test Case Number`, `@Test Case Name`, `@brief`, `@details`, `@param[in]`, `@param[out]`, `@return`
   - Apply to both new AND existing test cases when modifying a test file
   - Test Case Name should follow format: `<APIFunction>_<Scenario>Test<Positive|Negative>`

2. **Variable Declaration Placement (CRITICAL):**
   - Declare ALL variables at the beginning of the test function
   - NEVER declare variables in Act or Assert sections
   - Example: Declare `STATUS ret;` at the top, then assign `ret = function()` in Act section

3. **ILLEGAL_PARAMETER Test Verification:**
   - For ALL tests that expect `ILLEGAL_PARAMETER` return value, add verification that no backend operations occur
   - Add `EXPECT_CALL(GetCoreMock(), APIReadNVRAM(...)).Times(0)` before calling the API
   - This validates that parameter validation happens before any backend access

4. **Code Formatting:**
   - 4-space indentation (no tabs)
   - 80-character line limit
   - Proper bracket placement (K&R style)
   - C-style comments (`/* */`) in C code, not C++ comments (`//`)

### File Management Requirements:
5. **Do NOT Check In .gitignore Files:**
   - Build directories are already ignored by repository-level .gitignore
   - Do NOT create or commit `.gitignore` files in component test directories (e.g., `evo_tools/L2Tests/tests/<component>/.gitignore`)
   - If accidentally created, remove them before final commit

6. **Build Directory Handling:**
   - Build directories will be automatically ignored
   - No need to add local `.gitignore` files
   - Clean build directories before committing if accidentally staged

### Review Process Requirements:
7. **Address Review Comments Systematically:**
   - When updating test headers, update ALL test cases (1 through N) for consistency
   - Don't leave some test cases with old format and others with new format
   - Apply all style requirements uniformly across the entire test file

8. **Documentation Synchronization:**
   - Update `.rst` documentation files whenever test cases are added or modified
   - Ensure test counts in documentation match actual TEST_F count in code
   - Update both summary sections and detailed test case descriptions

**Example of Complete Test Following All Requirements:**
```cpp
/**
 * @Test Case Number: 14
 * @Test Case Name: STORAGE_API_GetVersionInfo_BothParametersNullTestNegative
 * @brief: Test STORAGE_API_GetVersionInfo with both output parameters NULL
 * @details: Verify that STORAGE_API_GetVersionInfo returns ILLEGAL_PARAMETER
 *           when both output parameters are NULL. This tests the API
 *           parameter validation layer before attempting NVRAM access.
 * @param[in]    : NULL pointers for both prev_nv_hdr and current_nv_hdr
 * @param[out]   : None
 * @return       : ILLEGAL_PARAMETER
 **/
TEST_F(StorageUtilComponentTest, negative_STORAGE_API_GetVersionInfo_BothParametersNull)
{
    STATUS ret;
    
    /* Arrange - Ensure no NVRAM read is attempted */
    EXPECT_CALL(GetCoreMock(), APIReadNVRAM(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    
    /* Act - Call with both NULL parameters */
    ret = STORAGE_API_GetVersionInfo(NULL, NULL);
    
    /* Assert - Function should return ILLEGAL_PARAMETER */
    EXPECT_EQ(ret, ILLEGAL_PARAMETER);
}
```
