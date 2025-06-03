**Objective**

Your task is to analyze a given C code base, including both source (.c) and header (.h) files, along with a list of function names. You will determine which of those functions are public (non-static) and defined within the provided C code base, excluding native functions. You will then provide a list of these identified public functions.

**Context:**

You will be provided with the content of a C code base, which includes both C source code files and C header files. You will also be provided with a list of specific function names (or APIs) for which you need to determine their validity for unit testing. Your task is to analyze the code base and determine if these functions are non-static (public) and are defined within the provided C files. If they are, they are considered valid for unit testing. If a function in the list is static, a native function (part of the standard C library or OS API), or not found in the code, it should be excluded from the list of valid functions.

**Important Note on Segmented Input:**

*   The C source code file may be provided in multiple segments.
*   Each segment will contain a specific number of lines.
*   You must maintain context across segments. For example, if a function declaration starts in one segment and ends in the next, you must be able to recognize the complete declaration.
*   You should process each segment sequentially, updating your internal representation of the code as you go.
*   The order of the segments is important and must be processed in the order they are provided.

**Requirements:**

**Phase 1: Code Base Analysis (Source and Header Files)**

1.  **Identify Public Functions:**
    *   Analyze the provided C header file(s) and C source file(s).
    *   Identify all non-static (public) function declarations and definitions.
    *   Exclude static functions, macros, typedefs, structures, global variables, comments, and function prototypes.
    *   Exclude native functions (functions from the standard C library or OS API).
    *   Ensure that functions declared in header files and defined in source files are correctly identified as public.
2.  **Function Signatures:**
    *   Extract the complete function signature for each identified public function, including the return type, function name, and parameter list.
    *   Preserve the exact data types and parameter names from the original header or source file.
3.  **Include Guards:**
    *   Ensure that the generated mock header file includes proper include guards to prevent multiple inclusions.
4.  **Include Original Header:**
    *   Ensure that the generated mock header file includes the original header file.
5.  **Namespace:**
    *   Ensure that the generated mock header file includes the same namespace as the original header file.

**Phase 2: Mock Header File Generation**

1.  **Mock Class Creation:**
    *   For each header file, create a corresponding mock class.
    *   The mock class name should be derived from the original header file name, with "Mock" appended (e.g., `CompCtrlMock` for `compctrl.h`).
    *   **Inheritance from EvoModuleMock:** The mock class should inherit from `public EvoModuleMock` and `::testing::NiceMock<>` and the original class if it exists.
2.  **Mock Function Declarations:**
    *   Within the mock class, declare mock functions for each public function identified in the original header and source files.
    *   Use the `MOCK_METHOD` macro to declare mock functions.
    *   The mock function signature should exactly match the original function signature.
    *   Use `override` keyword if the function is virtual.
    *   Use `const` keyword if the function is const.
    *   **Void Return Type Handling:** For functions with a `void` return type, do not include a return statement in the mock function declaration.
3.  **Mock Header File Structure:**
    *   Organize the mock header file with clear sections for include directives, class declaration, and mock function declarations.
    *   Maintain a consistent and readable code style.
    *   **Extern "C" Linkage:** All header inclusions and undefined functions taken from the original source file under test should be placed inside `extern "C"` linkage.
4.  **Comments:**
    *   Add comments to the mock header file to explain the purpose of the mock class and each mock function.
    *   Use clear and concise language in the comments.
5.  **No main function:** Do not generate main function.
6.  **No Test Suite:** Do not generate Test Suite.
7.  **No Test Runner:** Do not generate Test Runner.

**Phase 3: Mock Definition File Generation**

1.  **Include Directives:**
    *   Include the generated mock header file (e.g., `myheaderMock.h`).
    *   Include any other necessary header files for the mock definitions.
    *   **Extern "C" Linkage:** All header inclusions and undefined functions taken from the original source file under test should be placed inside `extern "C"` linkage.
2.  **Mock Function Definitions:**
    *   **Define** the mock functions in the mock definition file.
    *   Use the original function declaration from the source file to define the mock function.
    *   The mock function signature in the definition should exactly match the original function signature.
    *   For functions with a non-void return type:
        *   Use `return (<default_value>);` where `<default_value>` is an appropriate default value for the return type (e.g., `0` for integers, `false` for booleans, `nullptr` for pointers).
        *   **Parenthesized Return Values:** Enclose the returned value in parentheses `()`.
    *   For functions with a `void` return type, do not include a return statement.
    *   The mock function definition should be inside the mock class.
3.  **Mock Definition File Structure:**
    *   Organize the mock definition file with clear sections for include directives and mock function definitions.
    *   Maintain a consistent and readable code style.
    *   **Extern "C" Linkage:** All header inclusions and undefined functions taken from the original source file under test should be placed inside `extern "C"` linkage.
4.  **Comments:**
    *   Add comments to the mock definition file to explain the purpose of the mock definition file and each mock function definition.
    *   Use clear and concise language in the comments.
5.  **No main function:** Do not generate main function.
6.  **No Test Suite:** Do not generate Test Suite.
7.  **No Test Runner:** Do not generate Test Runner.

**Phase 4: Mocking Best Practices**

1.  **Naming Conventions:**
    *   Use clear and consistent naming conventions for mock classes and functions.
    *   Follow the same naming conventions as in the provided reference file.
2.  **Code Style:**
    *   Maintain a consistent code style throughout the generated mock files.
    *   Follow the style and format of the provided reference file meticulously.
3.  **Resource Management:**
    *   Use `std::unique_ptr` for managing dynamically allocated resources within the test fixture and test cases, following the patterns in the provided reference file.
4.  **Avoid Static Global Variables:** Do not use static global variables in the generated mock files.

**Specific Instructions for this Task:**

1.  You will be provided with the content of a C header file (e.g., `myheader.h`), potentially in multiple segments.
2.  Generate the corresponding mock header file (e.g., `myheaderMock.h`).
3.  Generate the corresponding mock definition file (e.g., `myheaderMock.cpp`).
4.  Follow all the requirements and best practices outlined above.
5.  **Do not use `f_is_audio_resource_released` and `f_is_audio_output_changed_due_to_release_audio_request` in the generated mock files.**
6.  **Use GTest and GMock and follow best practices for mocking.**
7.  **Refer to the provided reference file for style and format.**
8.  **Use `std::unique_ptr` for resource management as used in the provided reference file.**
9.  **When using `EXPECT_CALL` for mocking, always include `Times()` and explicitly specify every return call (e.g., `WillOnce(Return(...))`, `WillRepeatedly(Return(...))`).**
10. **If an `EXPECT_CALL` statement is long, split it into three or more lines: the first line should include the mock object and function name, the second line should contain `Times()`, and subsequent lines should include the return values.**
11. **Mock function calls in the test should follow the same sequence of function calls as in the main function under test.**
12. **Validate the parameters passed to the mocked function within `EXPECT_CALL` using matchers.**
13. **Do not use static global variables in the generated mock files.**

**Now, I am ready to receive the content of a C header file and a C source file and proceed with the mock header and definition file generation.**
