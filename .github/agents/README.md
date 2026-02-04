# Custom GitHub Copilot Agents for evo_middleware

This directory contains custom GitHub Copilot agent configurations for the evo_middleware repository. These agents provide specialized expertise for different aspects of development and maintenance.

## Available Agents

### 📖 story-writer-agent.md
**Purpose:** End-to-end feature development from requirements to production

**Expertise:**
- Requirements analysis and clarification
- Design documentation with architecture diagrams (RST format)
- Code implementation (orchestrates coding-agent)
- Code review throughout development lifecycle
- CodeQL security analysis
- L1 unit test creation (orchestrates l1-writer-agent)
- L1 test documentation generation
- L2 component test creation (orchestrates l2-writer-agent)
- L2 test documentation generation
- L3 integration test creation
- L3 test documentation generation
- CI/CD workflow integration (orchestrates workflow-agent)

**Use When:** Implementing complete features from user stories, creating comprehensive design docs with tests, or coordinating full development lifecycle

**Note:** This is an orchestrator agent that delegates to specialized agents (coding, testing, workflow) while handling design documentation, code review, and overall coordination. Includes comprehensive review capabilities to ensure quality at each development phase.

---

### 🔧 coding-agent.md
**Purpose:** C/C++ coding tasks, L1/L2/L3 test generation, and test documentation

**Expertise:**
- C/C++ best practices and coding standards
- Repository structure and organization
- Memory management and resource handling
- Code quality and maintainability
- Integration with existing codebase
- **L1 unit test generation with GTest/GMock**
- **L2 component test generation with real implementation**
- **L3 integration test generation**
- **Test documentation in reStructuredText (.rst) format**
- **Test coverage analysis (positive, negative, edge cases)**

**Use When:** 
- Writing or modifying C/C++ code in any part of the repository
- Generating L1 unit tests for C/C++ functions
- Generating L2 component-level integration tests
- Generating L3 integration tests for Android/Java components
- Creating test documentation for L1, L2, or L3 tests
- Implementing code features with accompanying tests
- Bug fixes requiring regression tests

**Integration:** 
- Used by story-writer-agent for code implementation tasks
- Can delegate to l1-writer-agent for complex L1 test scenarios
- Can delegate to l2-writer-agent for complex L2 component test scenarios
- Can delegate to l3-writer-agent for L3 workflow integration and analysis
- Complements l1-writer-agent, l2-writer-agent, and l3-writer-agent for comprehensive test development

---

### 🧪📝 l1-writer-agent.md
**Purpose:** End-to-end L1 (Level 1) test development including unit test generation, documentation, and code review

**Expertise:**
- Google Test (GTest) and Google Mock (GMock) frameworks
- Comprehensive test coverage (positive, negative, edge cases)
- Test organization and documentation
- Mocking and stubbing best practices
- reStructuredText (.rst) formatting and syntax
- Test documentation structure and organization
- Parameterized test suite documentation
- Code review for L1 tests and documentation
- Quality assurance and standards compliance

**Use When:** 
- Creating or maintaining L1 unit tests for C code
- Generating or updating test documentation for L1 unit tests
- Reviewing L1 test code and documentation for quality and correctness
- End-to-end L1 test development from code to docs

**Note:** Includes comprehensive code review capabilities for L1 tests, ensuring proper test coverage, mock usage, and documentation accuracy. Can delegate to coding-agent for source code modifications needed to support testing.

**Reference:** Merges capabilities from `evo_tools/prompts/L1_UnitTest_MetaPrompt.md`, `L1_Doc_Gen_Meta_Prompt.md`, and C/C++ code review standards

---

### 🔧📊 l2-writer-agent.md
**Purpose:** End-to-end L2 (Level 2) component test development including component integration test generation, build configuration, documentation, and code review

**Expertise:**
- Google Test (GTest) and Google Mock (GMock) frameworks for component testing
- Component-level integration testing (API → implementation → backend)
- Build configuration (src.mk, include.mk, defines.mk, CMakeLists.txt)
- Minimal mocking strategy (external dependencies only)
- Real component implementation testing
- reStructuredText (.rst) formatting and syntax for L2 documentation
- L2 test documentation structure (L2_testcases_summary.rst, component-specific detailed docs, index files)
- L2 workflow integration (L2components.md)
- Code review for L2 tests, build configuration, and documentation
- Quality assurance for component integration tests

**Use When:** 
- Creating or maintaining L2 component-level integration tests
- Generating or updating test documentation for L2 component tests (summary, detailed docs, and index files)
- Configuring build system for L2 tests (src.mk, include.mk, defines.mk)
- Reviewing L2 test code, build configuration, and documentation
- End-to-end L2 test development from component analysis to docs and workflow integration

**Note:** Includes comprehensive code review capabilities for L2 component tests, ensuring proper component integration testing, correct build configuration, minimal mocking approach, and accurate documentation. Follows a 7-step documentation workflow similar to L1 tests, including detailed component documentation and index files. Can delegate to coding-agent for component source code modifications.

**Reference:** Based on L2 test patterns from PR #1191, adapted from l1-writer-agent structure for component-level testing

---

### 📝📊🔍 l3-writer-agent.md
**Purpose:** End-to-end L3 (Level 3) test development including documentation, workflow analysis, code review, and integration validation

**Expertise:**
- RST (reStructuredText) format documentation
- L3 test suite documentation structure
- Test case documentation best practices
- GitHub Actions workflow analysis
- Failure classification (continuous vs intermittent)
- Project-based grouping (Tataplay, Bein, etc.)
- Trend analysis and reporting
- Root cause investigation
- Code review for L3 tests, documentation, and workflows
- Integration validation across code, docs, and workflows
- L3 code changes verification
- Review comments validation
- Workflow changes checking

**Use When:** 
- Creating, reviewing, or updating L3 test documentation in RST format
- Analyzing L3_DailyRun workflow failures or integration test issues
- Reviewing L3 test code, documentation, and workflows for quality and correctness
- Validating L3 changes across code, docs, and workflows
- End-to-end L3 test development and maintenance

**Note:** Includes comprehensive code review capabilities for L3 integration tests, covering test code quality, documentation accuracy, and workflow configuration correctness. Can delegate to coding-agent for code modifications and workflow-agent for workflow changes.

**Reference:** Combines capabilities from `.github/scripts/README_L3_FAILURE_ANALYSIS.md`, L3 documentation standards, and integration testing best practices

---

### ⚙️ workflow-agent.md
**Purpose:** General GitHub Actions workflow management

**Expertise:**
- Workflow design and creation
- Performance optimization
- Error handling and reliability
- Security and secrets management
- CI/CD best practices
- Troubleshooting workflow failures

**Use When:** Creating, modifying, or troubleshooting GitHub Actions workflows

**Integration:** Used by story-writer-agent and l3-writer-agent for workflow configuration and management

---

### 🏷️ pr-label-agent.md
**Purpose:** Automatic pull request labeling based on content analysis

**Expertise:**
- PR title and description analysis
- Changed files pattern detection
- Repository label management
- Intelligent label assignment
- Multi-label categorization (type, component, priority)

**Use When:** Automatically assigning labels to PRs that don't have any labels yet

**Note:** Only assigns labels to unlabeled PRs to avoid overriding manual label choices. Analyzes PR title, description, and changed files to determine appropriate labels.

---

### 🔍 code-analyser.md
**Purpose:** Crash analysis, defect detection, and log analysis

**Expertise:**
- Crash dump and stack trace analysis
- Defect detection (memory leaks, logic errors, resource management)
- Log file parsing and pattern recognition
- Root cause analysis
- Error correlation and trend identification
- Integration with CodeQL and Cppcheck
- Performance issue identification
- Systematic debugging methodology

**Use When:** 
- Analyzing application crashes or core dumps
- Investigating memory leaks or resource issues
- Parsing and analyzing log files for patterns
- Detecting code defects and vulnerabilities
- Troubleshooting intermittent failures
- Analyzing performance degradation
- Reviewing static analysis reports (CodeQL, Cppcheck)
- Investigating L3 test failures and workflow issues

**Note:** Focuses on analysis and diagnosis rather than implementation of fixes. Provides detailed reports with evidence-based recommendations that can be acted upon by other agents or developers.

**Integration:** Works with coding-agent for code context, l1/l2/l3-writer-agents for test analysis, and workflow-agent for CI/CD failure investigation.

---

## How to Use These Agents

### With GitHub Copilot

When working in the repository, GitHub Copilot will automatically detect and use the appropriate agent based on your task. You can also explicitly invoke an agent by mentioning its purpose in your request.

**Examples:**
- "Implement this feature from the user story" → Invokes story-writer-agent
- "Create design documentation with flow diagrams" → Invokes story-writer-agent
- "Review this code implementation" → Invokes story-writer-agent, l1-writer-agent, l2-writer-agent, or l3-writer-agent depending on context
- "Write C++ code for this module" → Invokes coding-agent
- "Generate unit tests and documentation for this function" → Invokes coding-agent or l1-writer-agent
- "Create L1 tests for this C file with documentation" → Invokes coding-agent or l1-writer-agent
- "Create L2 component tests for this component" → Invokes coding-agent or l2-writer-agent
- "Generate L3 integration tests for this component" → Invokes coding-agent or l3-writer-agent
- "Review these L1 tests" → Invokes l1-writer-agent
- "Review these L2 tests and build configuration" → Invokes l2-writer-agent
- "Analyze L3 workflow failures and document test suite" → Invokes l3-writer-agent
- "Review L3 test changes including code, docs, and workflow" → Invokes l3-writer-agent
- "Create a new CI workflow" → Invokes workflow-agent
- "Assign labels to this PR" → Invokes pr-label-agent
- "Analyze this crash dump" → Invokes code-analyser
- "Find the root cause of this memory leak" → Invokes code-analyser
- "Parse these log files for errors" → Invokes code-analyser
- "Investigate this intermittent failure" → Invokes code-analyser

### Agent Selection

Copilot selects agents based on:
- The files you're working with
- Your natural language request
- The context of your current task

### Best Practices

1. **Be Specific:** Clearly describe what you want to accomplish
2. **Provide Context:** Share relevant code, files, or error messages
3. **Iterate:** Work with the agent iteratively to refine solutions
4. **Validate:** Always review and test agent-generated code

## Agent Architecture

Each agent file follows this structure:

```markdown
---
name: agent-name
description: Brief description of agent's purpose
tools: [list, of, tools, agent, can, use]
---

# Agent Title

Detailed instructions, guidelines, and best practices for the agent...
```

## Maintenance

### Security and Permissions

This directory is protected by CODEOWNERS to ensure agent configurations are carefully reviewed:
- All changes to `.github/agents/` require approval from repository administrators
- This protection helps maintain security and quality of agent prompts
- See [CODEOWNERS Setup](../CODEOWNERS_SETUP.md) for details

### Updating Agents

When updating agent configurations:
1. Review the current agent to understand its purpose
2. Make targeted improvements based on feedback
3. Test the updated agent behavior
4. Document significant changes
5. Submit a pull request (requires admin approval per CODEOWNERS)

### Adding New Agents

To add a new agent:
1. Create a new `.md` file in this directory
2. Follow the standard agent structure with YAML frontmatter
3. Define clear purpose and expertise
4. List appropriate tools
5. Provide detailed instructions
6. Update this README
7. Submit a pull request (requires admin approval per CODEOWNERS)

## Integration with Repository

These agents complement existing documentation and tools:

- **L1 Prompts** (`evo_tools/prompts/`): Source material for L1 unit testing and documentation (integrated into l1-writer-agent)
- **L3 Scripts** (`.github/scripts/`): Tools for L3 workflow analysis (integrated into l3-writer-agent)
- **L3 Test Docs** (`evo_tools/droid/application/java/src/com/nds/droid/app/testcases/*/docs/`): L3 test documentation examples
- **Workflows** (`.github/workflows/`): GitHub Actions configurations

## Feedback and Improvements

If you find ways to improve these agents:
1. Test your improvements
2. Document the enhancement
3. Submit a pull request
4. Update related documentation

## Related Documentation

- [CODEOWNERS Setup](../CODEOWNERS_SETUP.md) - Security and permission configuration for this directory
- [GitHub Copilot Custom Agents Documentation](https://docs.github.com/en/copilot/concepts/agents/coding-agent/about-custom-agents)
- [L1 Unit Test Meta Prompt](../../evo_tools/prompts/L1_UnitTest_MetaPrompt.md)
- [L1 Doc Gen Meta Prompt](../../evo_tools/prompts/L1_Doc_Gen_Meta_Prompt.md)
- [L2 Test Summary Documentation](../../evo_tools/L2Tests/docs/L2_testcases_summary.rst)
- [L3 Failure Analysis README](../scripts/README_L3_FAILURE_ANALYSIS.md)
- [DocAgent Summary](../DOCAGENT_SUMMARY.md)
- [Workflow Analysis Overview](../README_WORKFLOW_ANALYSIS.md)

---

**Version:** 5.1  
**Created:** Oct 2024  
**Last Updated:** February 2025  
**Major Changes:** 
- v5.1: Added code-analyser agent for crash analysis, defect detection, and log analysis. Provides systematic debugging methodology and evidence-based root cause analysis capabilities.
- v5.0: Added l2-writer-agent for component-level integration test development. Updated coding-agent and story-writer-agent with L2 test generation capabilities. L2 tests focus on component integration (API → implementation → backend) with real component implementation and minimal mocking of external dependencies.
- v4.0: Security protection via CODEOWNERS
- v3.0: Integrated comprehensive code review capabilities into specialized agents
- v2.0: Merged L1 and L3 agents into unified writer agents
