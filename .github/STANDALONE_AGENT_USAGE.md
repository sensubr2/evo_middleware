# Using L1/L2/L3 Writer Agents as Standalone Agents

## Overview

The L1, L2, and L3 writer agents are **fully capable standalone agents** that can be used directly for test development tasks OR via delegation from story-writer-agent during feature development.

## Quick Reference

| Agent | Standalone Use | Via Story-Writer |
|-------|---------------|------------------|
| **l1-writer-agent** | ✅ Direct L1 test creation, review, documentation | Feature development with integrated L1 tests |
| **l2-writer-agent** | ✅ Direct L2 component testing, build config | Feature development with integrated L2 tests |
| **l3-writer-agent** | ✅ Direct L3 test docs, failure analysis, workflow | Feature development with integrated L3 tests |

## L1 Writer Agent - Standalone Usage

### When to Use Standalone

Use l1-writer-agent directly when:
- ✅ Adding L1 tests to existing code (no feature development)
- ✅ Creating extensive L1 test suites for multiple functions/modules
- ✅ Need expert L1 test review and quality assessment
- ✅ Batch L1 test generation is the primary task
- ✅ Focus exclusively on L1 unit testing and documentation
- ✅ Improving or refactoring existing L1 tests

### Example Invocations

```
Direct standalone usage:
- "Create comprehensive L1 tests for module X"
- "Generate L1 unit tests for all functions in file.c"
- "Review existing L1 tests for component Y and suggest improvements"
- "Create L1 test documentation for existing tests"
- "Generate L1 tests with extensive mocking for database.c"
```

### Capabilities

- Complete GTest/GMock expertise
- Test fixture design and resource management
- Comprehensive mocking and stubbing
- RST documentation generation
- Test quality review and assessment
- L1_testcases_summary.rst updates

## L2 Writer Agent - Standalone Usage

### When to Use Standalone

Use l2-writer-agent directly when:
- ✅ Creating or maintaining L2 component-level integration tests
- ✅ Adding L2 tests to existing components
- ✅ Need L2 test documentation and build configuration
- ✅ Reviewing L2 test code, build configuration, and documentation
- ✅ Focus exclusively on component integration testing
- ✅ End-to-end L2 test development from component analysis to docs

### Example Invocations

```
Direct standalone usage:
- "Create L2 component tests for storage_util"
- "Generate L2 tests for NVRAM component"
- "Review L2 test build configuration for component X"
- "Create L2 test documentation for existing component tests"
- "Add L2 integration tests for HAL component"
- "Configure build system for new L2 test component"
```

### Capabilities

- Component-level integration testing (API → implementation → backend)
- Build configuration (src.mk, include.mk, defines.mk)
- Minimal mocking strategy (external dependencies only)
- L2_testcases_summary.rst documentation
- L2components.md workflow integration
- Component test quality review

## L3 Writer Agent - Standalone Usage

### When to Use Standalone

Use l3-writer-agent directly when:
- ✅ Creating, reviewing, or updating L3 test documentation in RST format
- ✅ Analyzing L3_DailyRun workflow failures or integration test issues
- ✅ Investigating L3 test failures and providing actionable insights
- ✅ Reviewing L3 test code, documentation, and workflows for quality
- ✅ Validating L3 changes across code, docs, and workflows
- ✅ End-to-end L3 test development and maintenance
- ✅ Focus exclusively on integration testing and failure analysis

### Example Invocations

```
Direct standalone usage:
- "Analyze last night's L3_DailyRun failures"
- "Create L3 test documentation for new test suite"
- "Review L3 test code and workflow for quality"
- "Investigate intermittent L3 test failures for project X"
- "Generate L3 integration test documentation"
- "Validate L3 workflow configuration changes"
```

### Capabilities

- RST documentation generation and maintenance
- GitHub Actions workflow analysis
- Failure classification and trend analysis
- Root cause investigation
- Test code and documentation review
- Integration validation across code, docs, and workflows

## Story-Writer-Agent vs Standalone Usage

### Use Story-Writer-Agent When:

**Integrated Development:**
- ✅ Implementing new features that include both code and tests
- ✅ Need end-to-end feature development (design → code → tests → docs)
- ✅ Working on complete user stories or features
- ✅ Quick L1 tests alongside code changes

**Example:**
```
"Implement new authentication feature with L1 unit tests and L2 component tests"
→ Uses story-writer-agent (may delegate to L1/L2 agents internally)
```

### Use Test Writer Agents Standalone When:

**Focused Testing:**
- ✅ Adding tests to existing code (no feature development)
- ✅ Test review and quality improvement
- ✅ Extensive test suite creation
- ✅ Test documentation focus
- ✅ Failure analysis and investigation
- ✅ Build configuration and workflow integration

**Examples:**
```
"Create comprehensive L1 tests for existing authentication module"
→ Use l1-writer-agent directly

"Add L2 integration tests for storage component"
→ Use l2-writer-agent directly

"Analyze last week's L3 test failures"
→ Use l3-writer-agent directly
```

## Decision Tree

```
Need to work on tests?
├─ New feature with code + tests?
│  └─ Use story-writer-agent (integrated approach)
│
└─ Tests only for existing code?
   ├─ L1 unit tests?
   │  └─ Use l1-writer-agent standalone
   │
   ├─ L2 component tests?
   │  └─ Use l2-writer-agent standalone
   │
   └─ L3 integration tests/analysis?
      └─ Use l3-writer-agent standalone
```

## Key Principles

### 1. Agents Are Fully Independent

All test writer agents (L1/L2/L3) are **complete, standalone agents** with:
- Full tool access (bash, view, create, edit, etc.)
- Complete domain expertise
- Independent operation capability
- No dependency on story-writer-agent

### 2. Dual Usage Model

Each test writer agent supports:
- **Standalone mode**: Direct invocation for focused test tasks
- **Delegation mode**: Called by story-writer-agent during feature development

### 3. Choose Based on Task Focus

**Task = Feature Development?** → Use story-writer-agent
**Task = Test Development?** → Use test writer agent directly

### 4. Efficiency Guidelines

**Story-writer-agent advantages:**
- Already understands code (just wrote it)
- Integrated workflow (no context switching)
- Good for simple to moderate tests

**Standalone agent advantages:**
- Specialized expertise and focus
- Better for complex test scenarios
- Better for batch operations
- Better for test analysis and review

## Examples by Scenario

### Scenario 1: Adding Tests to Legacy Code

**Task:** Add comprehensive L1 tests to existing module that has no tests

**Best Choice:** l1-writer-agent (standalone)

**Why:** 
- No feature development involved
- Focus exclusively on test creation
- May need extensive mocking and fixtures
- Specialized L1 expertise beneficial

**Invocation:**
```
"Create comprehensive L1 unit tests for legacy_module.c including positive, 
negative, and edge cases with proper mocking"
```

### Scenario 2: New Feature Development

**Task:** Implement new feature with code, L1 tests, and L2 tests

**Best Choice:** story-writer-agent

**Why:**
- Integrated development (code + tests)
- Story-writer understands feature context
- Can delegate to L1/L2 agents if needed
- More efficient workflow

**Invocation:**
```
"Implement new caching feature with L1 unit tests and L2 component tests"
```

### Scenario 3: Test Failure Investigation

**Task:** Analyze L3_DailyRun failures from last night

**Best Choice:** l3-writer-agent (standalone)

**Why:**
- Specialized workflow analysis capability
- Focus on failure investigation
- No code development involved
- Need trend analysis and reporting

**Invocation:**
```
"Analyze L3_DailyRun workflow failures from 2025-02-18, classify by type,
and provide actionable recommendations"
```

### Scenario 4: Component Integration Testing

**Task:** Add L2 tests for existing storage component

**Best Choice:** l2-writer-agent (standalone)

**Why:**
- Component already exists
- Need build configuration setup
- Focus on integration testing
- Specialized L2 expertise beneficial

**Invocation:**
```
"Create L2 component integration tests for storage_api component,
including build configuration and documentation"
```

### Scenario 5: Test Quality Review

**Task:** Review and improve existing L1 tests for quality

**Best Choice:** l1-writer-agent (standalone)

**Why:**
- Focus on test quality assessment
- No code changes involved
- Specialized test review expertise
- May need comprehensive refactoring

**Invocation:**
```
"Review L1 tests for network module and suggest improvements for coverage,
mocking strategy, and test organization"
```

## Summary

### All Test Writer Agents Are Standalone-Capable ✅

- **l1-writer-agent**: Fully independent L1 unit testing specialist
- **l2-writer-agent**: Fully independent L2 component testing specialist
- **l3-writer-agent**: Fully independent L3 integration testing specialist

### Choose Based on Task

- **Feature development** → story-writer-agent
- **Test development** → Use appropriate test writer agent directly

### Benefits of Standalone Usage

1. ✅ Direct access to specialized expertise
2. ✅ Better for complex test scenarios
3. ✅ Better for batch operations
4. ✅ Better for test analysis and review
5. ✅ No context switching overhead
6. ✅ Focused on testing excellence

### Both Models Supported

You can use test writer agents:
- **Standalone** - When testing is the primary focus
- **Via delegation** - When integrated with feature development

**Choose the model that fits your task!**

---

**Related Documentation:**
- [Agent Configuration README](.github/agents/README.md)
- [L1 Writer Agent](.github/agents/l1-writer-agent.md)
- [L2 Writer Agent](.github/agents/l2-writer-agent.md)
- [L3 Writer Agent](.github/agents/l3-writer-agent.md)
- [Story Writer Agent](.github/agents/story-writer-agent.md)
