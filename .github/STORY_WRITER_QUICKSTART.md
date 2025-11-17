# Story Writer Agent - Quick Start Guide

## Overview

The Story Writer Agent is an orchestrator agent that handles end-to-end feature development from requirements to production, including design docs, code, tests, and workflow integration.

## When to Use

Use the Story Writer Agent when you need to:
- Implement a complete feature from a user story
- Create design documentation with architecture diagrams
- Develop code with comprehensive testing (L1 unit tests and L3 integration tests)
- Ensure security through CodeQL analysis
- Integrate tests into CI/CD workflows

## What It Does

The Story Writer Agent coordinates the entire feature development lifecycle:

1. **Requirements Analysis** - Understands and clarifies functional requirements
2. **Design Documentation** - Creates comprehensive .rst design docs with flow diagrams
3. **Code Implementation** - Delegates to coding-agent for source code
4. **Security Analysis** - Runs CodeQL to identify vulnerabilities
5. **L1 Unit Testing** - Delegates to l1-unittest-agent for Google Test suites
6. **L1 Documentation** - Generates unit test documentation in .rst format
7. **L3 Integration Testing** - Creates Java-based integration tests
8. **L3 Documentation** - Generates integration test documentation in .rst format
9. **Workflow Integration** - Delegates to workflow-agent to enable tests in CI/CD

## How to Use

### Basic Usage

Simply provide the agent with a user story or functional requirements:

```
Implement feature X that does Y:

Requirements:
1. Process data from source A
2. Transform data according to rules
3. Send to destination B
4. Handle errors gracefully

Target Components: HAL/feature_x
Target Projects for L3: Tataplay, Bein
```

### What You'll Get

The agent will produce:

1. **Design Document** - `design_feature_x.rst` with:
   - Architecture overview
   - Component interaction diagrams
   - Sequence diagrams
   - API specifications
   - Testing strategy

2. **Source Code** - Implemented by coding-agent:
   - Header files
   - Implementation files
   - Build system integration
   - Following middleware coding standards

3. **Security Analysis** - CodeQL results and fixes

4. **L1 Unit Tests** - Created by l1-unittest-agent:
   - Comprehensive Google Test suites
   - Positive and negative scenarios
   - Boundary conditions
   - Proper mocking

5. **L1 Test Documentation** - `L1_test_documentation.rst` with:
   - Test case summary table
   - Detailed test descriptions
   - Expected results

6. **L3 Integration Tests** - Java test classes:
   - End-to-end scenarios
   - Multi-component integration
   - Error handling tests

7. **L3 Test Documentation** - `L3_test_documentation.rst` with:
   - Test suite summary
   - Test case details
   - Validation points

8. **Workflow Updates** - Modified by workflow-agent:
   - Updated L3 workflow files
   - Test execution configuration
   - Artifact collection setup

## Example Request

```
Create a new feature for data encryption:

User Story: As a system operator, I want to encrypt sensitive data before 
transmission so that data is protected in transit.

Functional Requirements:
1. Accept plaintext data as input
2. Encrypt using AES-256 algorithm
3. Return encrypted data
4. Handle encryption failures gracefully
5. Log encryption operations

Acceptance Criteria:
- Data is properly encrypted using AES-256
- Encryption key is securely managed
- Errors are handled and logged
- Performance: <10ms for 1KB data

Components:
- Create new module: security/encryption
- Target projects for L3: Tataplay, Bein, Airtel
```

## What the Agent Will Do

1. **Analyze Requirements** - Parse and understand the feature requirements
2. **Create Design** - Generate design document with:
   ```
   security/encryption/design_encryption.rst
   - Architecture diagrams
   - Encryption flow sequence diagram
   - API specification
   - Security considerations
   ```

3. **Implement Code** - Delegate to coding-agent:
   ```
   security/encryption/include/encryption.h
   security/encryption/src/encryption.c
   security/encryption/src/Makefile
   ```

4. **Run Security Scan** - Execute CodeQL and fix any alerts

5. **Create Unit Tests** - Delegate to l1-unittest-agent:
   ```
   security/encryption/test/test_encryption.cpp
   - Test encryption with valid data
   - Test with invalid keys
   - Test boundary conditions
   - Test error handling
   ```

6. **Document Unit Tests**:
   ```
   security/encryption/test/L1_test_documentation.rst
   - Comprehensive test case table
   - Test descriptions
   ```

7. **Create Integration Tests**:
   ```
   evo_tools/droid/.../EncryptionL3Test.java
   - End-to-end encryption test
   - Integration with other components
   ```

8. **Document Integration Tests**:
   ```
   evo_tools/droid/.../L3_encryption_documentation.rst
   - L3 test scenarios
   - Validation criteria
   ```

9. **Update Workflows** - Delegate to workflow-agent:
   ```
   .github/workflows/L3_tataplay_vstb.yml
   .github/workflows/L3_bein_vstb.yml
   .github/workflows/L3_airtel_vstb.yml
   - Add encryption test suite
   - Configure test parameters
   ```

## Agent Delegation

The Story Writer Agent delegates to specialized agents:

- **coding-agent** - For all C/C++ code implementation
- **l1-unittest-agent** - For creating Google Test suites
- **workflow-agent** - For modifying GitHub Actions workflows

The Story Writer Agent itself handles:
- Requirements analysis
- Design documentation
- L3 integration tests (Java)
- Test documentation generation
- CodeQL security analysis
- Overall coordination

## Best Practices

### Provide Clear Requirements
- Be specific about what the feature should do
- Include acceptance criteria
- Specify affected components
- List target projects for L3 testing

### Review Deliverables
- Check design documentation is comprehensive
- Verify code follows standards (delegated work)
- Ensure tests have good coverage
- Validate documentation is accurate

### Iterate if Needed
- Request clarifications if requirements are unclear
- Ask for additional diagrams if architecture is complex
- Request more test scenarios if coverage is insufficient

## Common Use Cases

### New Feature Development
```
Create new feature X with:
- Requirements: [list]
- Components: [paths]
- L3 targets: [projects]
```

### Feature Enhancement
```
Enhance existing feature Y to add Z:
- Current state: [description]
- New requirements: [list]
- Affected components: [paths]
```

### Bug Fix with Tests
```
Fix bug in component C:
- Issue: [description]
- Root cause: [analysis]
- Fix approach: [description]
- Update tests: [requirements]
```

## Verification

After the agent completes work, verify:
- [ ] Design document exists and is comprehensive
- [ ] Source code compiles without errors
- [ ] CodeQL scan passes (or alerts are addressed)
- [ ] L1 tests pass and have good coverage
- [ ] L1 test documentation is complete
- [ ] L3 tests are created and documented
- [ ] L3 workflows are updated
- [ ] All documentation is in valid RST format

## Tips

1. **Be Specific**: Provide detailed requirements rather than vague descriptions
2. **Include Context**: Reference existing code or patterns to follow
3. **Define Scope**: Clearly state what's in and out of scope
4. **Specify Targets**: Always list target projects for L3 testing
5. **Review Work**: Check all deliverables meet your needs

## Support

For questions or issues with the Story Writer Agent:
- Check the full agent documentation: `.github/agents/story-writer-agent.md`
- Review examples in this guide
- Consult with the team

## Related Documentation

- [Story Writer Agent Details](.github/agents/story-writer-agent.md)
- [Coding Agent](.github/agents/coding-agent.md)
- [L1 Unit Test Agent](.github/agents/l1-unittest-agent.md)
- [Workflow Agent](.github/agents/workflow-agent.md)
- [Agents Overview](.github/agents/README.md)

---

**Last Updated:** November 2025
