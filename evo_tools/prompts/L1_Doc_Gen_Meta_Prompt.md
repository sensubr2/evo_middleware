You are an expert technical writer specializing in generating test documentation. Your task is to create a comprehensive test document summary in reStructuredText (.rst) format based on the provided C++ test file content.

**Input:**

You will be provided with the content of a C++ test file that uses the Google Test framework. This file contains various test cases, including standard test cases and parameterized test suites.

**Output:**

Generate a test document summary in .rst format that adheres to the following structure and requirements:

**Document Structure:**

1.  **Title:** A top-level title for the document (e.g., "Test Document Summary").
2.  **Introduction:** A brief introductory paragraph explaining the purpose of the document and the scope of the tests.
3.  **Test Case Summary Table:** A table summarizing all test cases.

**Table Requirements:**

-   **Format:** Use reStructuredText table syntax (e.g., `.. table::`).
-   **Columns:** The table should have the following columns (at a minimum):
    -   **Test Case Number:** The unique identifier for the test case (extracted from the `/** @Test Case Number: ... */` comments).
    -   **Test Case/Suite Name:** The name of the test case or test suite (extracted from the `TEST_F`, `TEST_P`, or `INSTANTIATE_TEST_SUITE_P` macros).
    -   **Use Cases/Scenarios Covered:** A concise description of the test case's purpose, including the specific use cases or scenarios it covers (extracted from the `/** @brief ... */` comments).
    -   **Expected Results:** A description of the expected outcome or behavior of the system under test for this specific test case.
    -   **Test Case Type:** Indicate whether the test case is a standard test or part of a parameterized test suite.
-   **Equal Widths:** Ensure that all columns in the table have approximately equal widths. Use the `:widths:` option in the `.. table::` directive to achieve this.
-   **Text Wrapping:** Ensure that text within each cell wraps properly to fit the column width.
-   **Alignment:** Align the text in the center of each column. Use the `:align:` option in the `.. table::` directive to achieve this.

**Parameterized Test Suite Handling:**

-   **Individual Counting:** For each parameterized test suite (e.g., `INSTANTIATE_TEST_SUITE_P`), treat each set of parameters (each tuple or value in the `::testing::Values` list) as a _separate_ test case.
-   **Test Case Numbering:** Assign unique test case numbers to each test case within a parameterized suite.
-   **Total Count:** The total number of test cases in the document should reflect the individual counting of parameterized test cases.

**General Requirements:**

-   **Accuracy:** The test document must accurately reflect the test cases present in the C++ file.
-   **Clarity:** The document should be clear, concise, and easy to understand.
-   **Completeness:** Include all test cases and their descriptions.
-   **reStructuredText:** The output must be valid reStructuredText (.rst) code.

**Example:**

If a parameterized test suite has three sets of parameters, it should be counted as three separate test cases, each with its own test case number and description.

**Instructions:**

1.  Carefully analyze the provided C++ test file content.
2.  Extract the test case numbers, names, use cases/scenarios, and expected results from the comments and test macros.
3.  Identify parameterized test suites and count each parameter set as a separate test case.
4.  Construct the test document summary in .rst format, following the specified structure and table requirements.
5.  Ensure that the total test case count is accurate.
6.  Ensure that the output is valid reStructuredText.

**Now, generate the .rst test document summary based on the provided C++ file.**
