# L2 Test Documentation Generation Guide

This document defines the documentation generation workflow and standards for L2 component-level tests in the evo_middleware repository.

## Overview

Generate test documentation that:
- Provides comprehensive summaries of L2 component tests
- Follows reStructuredText (.rst) format standards
- Documents component integration paths and coverage
- Updates the central L2_testcases_summary.rst file
- Helps developers and reviewers understand component test coverage
- **AUTOMATICALLY updates component-specific .rst documentation whenever test cases are modified** (test names, descriptions, counts, etc.)

**Critical Rule: Automatic Documentation Updates**
- **ALWAYS** update the corresponding component .rst file (`evo_tools/L2Tests/tests/<component>/docs/<component>_testcases_summary.rst`) when:
  - Test case names are changed or renamed
  - New test cases are added
  - Test case descriptions are modified
  - Test counts change
  - Test purposes or expected results are updated
- This update must happen **automatically** as part of any test modification commit
- Do NOT wait for explicit requests to update documentation
- Documentation must stay synchronized with test code at all times

## Documentation Workflow Structure

When working with L2 test documentation, **ALWAYS** follow this structured workflow:

### Step 1: Identify Component from PR Changes

**Objective:** Determine which component is being tested based on the PR changes.

**Process:**
1. Examine the file paths of changed test files in the PR
2. Extract the component name from the directory structure
   - Example: `evo_tools/L2Tests/tests/storage_util/storage_utilTest.cpp` → Component: `storage_util`
   - Example: `evo_tools/L2Tests/tests/AppEngine/periodicrebootTest.cpp` → Component: `AppEngine`
3. Map the directory structure to component names used in `L2_testcases_summary.rst`

**Component Naming Convention:**
- Use the exact component name as it appears in `L2_testcases_summary.rst`
- Component names are typically the directory name under `evo_tools/L2Tests/tests/`
- Common components: storage_util, AppEngine, etc.

### Step 2: Check if Documentation Already Exists

**Objective:** Determine if the component already has a section in `L2_testcases_summary.rst`.

**Process:**
1. **ALWAYS** view the current content of `evo_tools/L2Tests/docs/L2_testcases_summary.rst`
2. Search for the component section using the pattern:
   - Look for section headers like `storage_util Component L2 Test cases Summary`
   - Look for anchor references like `.. _storage_util_component_l2_testcases_summary:`
3. Identify if the component section exists with a table of test cases
4. Note the current test case count and existing test files documented

**Section Identification Pattern:**
```rst
.. _<component_name>_component_l2_testcases_summary:

<Component Name> Component L2 Test cases Summary 
-------------------------------------------------------

This section summarizes the L2 component-level test cases implemented for the <component_name> component.

.. list-table::
   :widths: 30 15 55
   :header-rows: 1

   * - Testcase File Name
     - Test Case Count
     - Test Cases File Summary
```

### Step 3: Update Documentation Based on Existence Check

#### Step 3a: If Documentation Already Exists - UPDATE Mode

**Objective:** Update the existing component section with new or modified test information.

**Process:**
1. Locate test file entry in component's table
2. Update test count and summary if file exists, or add new row if new file
3. Update Component Summary Table at top (counts, pass %, status)
4. Update total counts in both Summary Table and component total line
5. Preserve all other component sections

#### Step 3b: If No Documentation Exists - CREATE Mode

**Objective:** Create a new component section in `L2_testcases_summary.rst`.

**Process:**
1. Add to Component Summary Table (top): new row with component, counts, status (alphabetical order)
2. Insert new component section alphabetically before final sections
3. Include: anchor, header, intro, list-table (widths 30 15 55), test entry, total line
4. Update total test counts

### Step 4: Generate Test File Summary

**Objective:** Create a comprehensive summary of the test file for the table entry.

**Summary Guidelines:**
- Describe the component integration being tested
- Mention key API functions covered
- List major test categories (parameter validation, integration paths, etc.)
- Highlight coverage areas (API layer, implementation layer, etc.)
- Keep to 1-3 sentences, comprehensive but concise

**Summary Template:**
```
This L2 test suite validates the <component> component integration with <subsystem>. 
Tests cover <test_categories>. 
Tests use <test_approach>.
```

**Summary Examples:**
- "This L2 test suite validates the storage_util component integration with NVRAM subsystem. Tests cover API parameter validation (NULL pointer checks), component integration paths (storage_api → NVRAM layer), memory handling with different structure instances, return value consistency, multiple call scenarios, structure size validation, and basic execution validation. Tests use definite expected return values with proper assertions."

### Step 5: Generate Component-Specific Detailed Documentation

**Objective:** Create detailed test case documentation for the component (similar to L1 detailed docs).

**Documentation Location:** `evo_tools/L2Tests/tests/<component_name>/docs/<testfile>_testcases_summary.rst`

**When to Create:** Complex component integration, detailed explanation needed, comprehensive coverage documentation

**Documentation Structure:**

```rst
Test Case Documentation for <testfile>.cpp
-------------------------------------------

L2 component-level test cases for <component_name> component integration.

Coverage: Component integration, API parameter validation, multiple call scenarios, memory handling, robustness

Test Suite Overview
===================

Verifies component integration: API → implementation → backend paths, parameter validation, data flow, error handling

Test Case Details
==================

Table with columns: Sr. No., Test Case/Test Suite, Scenarios Covered, Expected Result

Test Environment Configuration
================================

**Build Configuration:** All component source files compiled, feature flags, external dependencies mocked, mock exclusions

Test Execution Results
======================

**Build Status:** CMake, compilation, linking status and warnings
**Test Execution:** Total/Passed/Failed counts, success rate, execution time

Test Coverage
=============

Coverage for: API Layer (parameter validation, return values), Integration Layer (component interaction paths), Memory Management, Robustness, Build Integration

Summary
=======

Validate component integration from API through implementation to backend layer.
```

**Detailed Documentation Guidelines:**
- Emphasize component-level integration (API → implementation → backend)
- Document which layers tested together, what's real vs mocked
- Number test cases, describe integration scenarios and expected results
- Document build config: feature flags, mocked dependencies, exclusions
- Highlight robustness aspects tested

### Step 6: Update L2components.md

**Objective:** Ensure the component is listed in the L2 components file for workflow execution.

**Process:**
1. View `evo_tools/L2components.md`
2. Check if component is already listed
3. If not listed, add component name on a new line
4. Components should be one per line
5. No special formatting required

**Example L2components.md:**
```
storage_util
AppEngine
```

### Step 7: Create Index Documentation (Optional)

**Objective:** Create an index file with short description of component test structure.

**Documentation Location:**
- Path: `evo_tools/L2Tests/tests/<component_name>/docs/index.rst`
- Purpose: Provide overview of all test files in the component

**Index Structure:**

```rst
<Component Name> L2 Test Documentation
======================================

This directory contains L2 component-level test documentation for the <component_name> component.

Overview
========

The <component_name> component provides <brief description of component functionality>.
L2 tests validate the integration of <describe what layers/modules are integrated>.

Test Files
==========

The following test files are included in this component:

.. list-table::
   :widths: 30 70
   :header-rows: 1

   * - Test File
     - Description
   * - <testfile1>.cpp
     - <Short description of what this test file covers>
   * - <testfile2>.cpp  
     - <Short description>

Test Coverage
=============

The L2 test suite for this component covers:

- **API Layer Testing**: <description>
- **Integration Testing**: <description>

Documentation Files
===================

List of detailed documentation files for each test file

Component Structure
===================

Directory tree showing test files, docs, and build config

Related Documentation
=====================

Links to main L2 summary and component source
```

**Index Guidelines:** Create for multiple test files or complex structure. Include component description, test files list, coverage overview, and structure diagram. Update when adding test files.

## Core Principles and Best Practices

### Documentation Quality Standards

**Key Requirements:** 
- Extract accurate test info (counts, names, paths)
- Count TEST_F correctly
- Use RST syntax with widths 30 15 55
- Document integration paths (API → implementation → backend)
- Update Summary Table and L2components.md

**Quality Dimensions:** 
- **Accuracy**: Counts match TEST_F
- **Completeness**: All files/paths documented
- **Clarity**: Component focus emphasized
- **Consistency**: Uniform format
- **Maintainability**: Easy updates

### L2 Test Case Counting

Each TEST_F = 1 test case (rarely use parameterized tests)

### RST Formatting

Use standard RST syntax, `.. list-table::` directive with proper column widths (30 15 55)

## Quality Checklist

**Workflow:** 
- Follow 7-step process
- Check existence in L2_testcases_summary.rst
- Use UPDATE/CREATE mode

**L2_testcases_summary.rst:** 
- Update Component Summary Table (top)
- Correct widths (30 15 55)
- Accurate counts
- Preserve other sections

**Detailed Docs (when created):** 
- Location: `evo_tools/L2Tests/tests/<component>/docs/<testfile>_testcases_summary.rst`
- Include test details table
- Document build config
- Document test results
- Document coverage

**Index (when created):** 
- Location: `evo_tools/L2Tests/tests/<component>/docs/index.rst`
- Include overview
- Include test files list
- Include coverage summary
- Include structure diagram

**L2components.md:** 
- Add component in alphabetical order

## Common Documentation Issues

**Documentation Issues:**
- Count mismatches (test count doesn't match actual TEST_F count)
- RST errors or incorrect table widths
- Missing sections/updates in L2_testcases_summary.rst
- Wrong file locations for detailed docs
- Not emphasizing component integration
- Missing numbered test case comments

**Solutions:**
- Always count TEST_F macros in test file
- Use widths: 30 15 55 for list-table
- Update Component Summary Table at top
- Follow exact file location patterns
- Emphasize API → implementation → backend paths
- Include sequential test case numbers in documentation
