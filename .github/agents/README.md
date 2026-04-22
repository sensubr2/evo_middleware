# Custom GitHub Copilot Agents for evo_middleware

This directory contains custom GitHub Copilot agent configurations for the evo_middleware repository. These agents provide specialized expertise for different aspects of development and maintenance.

> **📚 For implementation details, improvements, and best practices, see [agents_impl.md](agents_impl.md)**

## Available Agents

### 💻 code-writer-agent.md
**Purpose:** End-to-end feature development from requirements to production

**Expertise:**
- Requirements analysis and clarification
- Code implementation and review throughout development lifecycle
- C/C++ coding with strict adherence to middleware standards
- CodeQL security analysis
- **L1 unit test creation and documentation (IMPLEMENTS DIRECTLY)** ⭐
- L2 component test creation and documentation
- L3 integration test creation and documentation
- CI/CD workflow integration (orchestrates workflow-agent)
- Delegates design documentation to code-designer-agent for complex features

**Use When:** Implementing complete features, coordinating full development lifecycle, writing code with tests

**L1 Test Implementation:** Code-writer-agent implements L1 tests directly in ~95% of cases. It has comprehensive GTest/GMock expertise, mocking guidelines, and test documentation capabilities. Delegation to l1-writer-agent is rarely needed (only for truly unfamiliar patterns or parallel work on many files).

**Design Documentation:** For complex features requiring comprehensive flow diagrams, delegates to code-designer-agent. For simple features, creates basic design documentation directly.

**Note:** This is the primary orchestrator agent that has direct access to code implementation tools and can handle most development tasks directly, including L1 test creation. It delegates to specialized agents (code-designer, l1-writer, l2-writer, l3-writer, workflow-agent) only for complex scenarios requiring deep expertise or parallel work.

---

### 📐 code-designer-agent.md
**Purpose:** Comprehensive design documentation with unified flow diagrams

**Expertise:**
- Unified two-phase design flow approach (component-wise + data flow)
- reStructuredText (.rst) formatting for design documents
- ASCII Art, PlantUML, and Mermaid syntax for diagrams
- Component architecture documentation
- Data flow and sequence diagrams
- Design review and quality standards

**Use As Standalone Agent When:**
- Need comprehensive architecture diagrams for a feature
- Creating design specifications for review before coding
- Documenting system design for existing code
- Updating or refining existing design documentation
- Complex features with >5 components requiring detailed flow diagrams

**Use Via Code-Writer-Agent When:**
- Developing new features that require integrated design + implementation

**Note:** This agent specializes in creating comprehensive design documentation with both component-wise (structural) and data flow (operational) diagrams. Can be used standalone for design-only work or delegated to by code-writer-agent during feature development.

---

### 🧪📝 l1-writer-agent.md
**Purpose:** Specialized L1 unit test development and documentation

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

**Use As Standalone Agent When:**
- Dedicated L1 unit test creation for existing code
- Need comprehensive L1 test review and quality assessment
- Generating test documentation for existing L1 tests
- Expert-level L1 testing guidance and best practices
- Creating extensive test suites with complex mocking requirements
- Batch creation of L1 tests for multiple functions/modules

**Use Via Story-Writer-Agent When:**
- Implementing new features that include both code and tests (more efficient)
- Simple to moderate L1 tests alongside feature development

**Note:** This agent can be used **both standalone and via delegation**. Story-writer-agent has L1 capabilities for efficiency during feature development, but l1-writer-agent provides specialized expertise when L1 testing is the primary focus.

**Reference:** Merges capabilities from `evo_tools/prompts/L1_UnitTest_MetaPrompt.md`, `L1_Doc_Gen_Meta_Prompt.md`, and C/C++ code review standards

---

### 🔧📊 l2-writer-agent.md
**Purpose:** Specialized L2 component-level integration test development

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

**Use As Standalone Agent When:**
- Creating or maintaining L2 component-level integration tests
- Generating or updating test documentation for L2 component tests
- Configuring build system for L2 tests (src.mk, include.mk, defines.mk)
- Reviewing L2 test code, build configuration, and documentation
- End-to-end L2 test development from component analysis to docs and workflow integration
- Adding L2 tests to existing components

**Use Via Story-Writer-Agent When:**
- Implementing new features that include both component code and L2 tests (integrated approach)

**Note:** This agent is **designed for standalone use** and provides comprehensive L2 testing expertise. It can also be delegated to by story-writer-agent when needed. Use directly when L2 component testing is the primary task.

**Reference:** Based on L2 test patterns from PR #1191, adapted from l1-writer-agent structure for component-level testing

---

### 🏗️🔧 l2-framework-creator-agent.md
**Purpose:** Scaffolding the complete L2 component test framework infrastructure for new components

**Expertise:**
- Creating `XxxCommonMock.h/.cpp` mock classes for external dependencies
- Composing `MultiMock` from individual CommonMock classes
- Creating `EvoBaseFixture` test fixtures
- Build configuration (`CMakeLists.txt`, `src.mk`, `include.mk`, `defines.mk`)
- Hardcopy stub headers for missing platform/OS headers
- All rules from `l2-writer-agent` (GMock expectations, assertions, naming, CI keepalive)

**Use As Standalone Agent When:**
- Bootstrapping L2 test infrastructure for a brand-new component (no existing framework)
- Need to create mock classes, MultiMock, and fixtures from scratch
- Setting up the complete build scaffolding for an L2 test area
- Creating hardcopy stub headers for missing includes

**Note:** This agent is a **superset of `l2-writer-agent`** — it covers the scaffolding layer that `l2-writer-agent` assumes already exists. Once the framework is in place, use `l2-writer-agent` for writing additional test cases on top of it.

**Reference:** Canonical examples — `evo_tools/L2Tests/tests/storage_util/` (MultiMock + EvoBaseFixture pattern)

---

### 📝📊🔍 l3-writer-agent.md
**Purpose:** End-to-end L3 integration test development, documentation, and workflow analysis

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

**Use As Standalone Agent When:**
- Creating, reviewing, or updating L3 test documentation in RST format
- Analyzing L3_DailyRun workflow failures or integration test issues
- Reviewing L3 test code, documentation, and workflows for quality and correctness
- Validating L3 changes across code, docs, and workflows
- End-to-end L3 test development and maintenance
- Investigating L3 test failures and providing actionable insights

**Use Via Story-Writer-Agent When:**
- Implementing new features that include L3 integration tests alongside feature code

**Note:** This agent is **designed for standalone use** and provides comprehensive L3 testing expertise. It has specialized workflow analysis capabilities and can investigate test failures. Use directly when L3 testing, documentation, or analysis is the primary focus.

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

**Integration:** Works with story-writer-agent for code context, l1/l2/l3-writer-agents for test analysis, and workflow-agent for CI/CD failure investigation.

---

### 🛠️ agent-creator.md
**Purpose:** Creating and maintaining GitHub Copilot custom agents with consistent standards

**Expertise:**
- Agent structure and formatting standards
- Word limit management (3000-word maximum)
- Duplication detection and removal
- Content optimization techniques
- Agent integration documentation
- Quality assurance for agent configurations
- YAML frontmatter configuration
- Documentation maintenance

**Use When:**
- Creating new custom agents for the repository
- Upgrading existing agents that exceed word limits
- Optimizing agents to remove duplication
- Ensuring agents follow consistent standards
- Maintaining agent documentation and README
- Reviewing agent quality before deployment

**Note:** This agent enforces the 3000-word limit for all agents and provides systematic optimization techniques. Use when creating new agents or when existing agents become too large or contain duplicates.

---

## How to Use These Agents

### With GitHub Copilot

When working in the repository, GitHub Copilot will automatically detect and use the appropriate agent based on your task. You can also explicitly invoke an agent by mentioning its purpose in your request.

**Examples:**
- "Implement this feature" → Invokes code-writer-agent
- **"Create comprehensive design documentation with flow diagrams" → Invokes code-designer-agent** 🔥
- "Review this code implementation" → Invokes code-writer-agent, l1-writer-agent, l2-writer-agent, or l3-writer-agent depending on context
- "Write C++ code for this module" → Invokes code-writer-agent
- **"Generate unit tests and documentation for this function" → Invokes code-writer-agent** ⭐
- **"Create L1 tests for this C file with documentation" → Invokes code-writer-agent OR l1-writer-agent** ⭐
- **"Create comprehensive L1 test suite for multiple modules" → Invokes l1-writer-agent** 🔥
- **"Review and improve existing L1 tests for quality" → Invokes l1-writer-agent** 🔥
- **"Create L2 component tests for this component" → Invokes l2-writer-agent** 🔥
- **"Scaffold the L2 test framework for a new component" → Invokes l2-framework-creator-agent** 🔥
- **"Create CommonMock, MultiMock, and fixtures for a new L2 test area" → Invokes l2-framework-creator-agent** 🔥
- **"Review L2 component integration tests" → Invokes l2-writer-agent** 🔥
- **"Generate L3 integration tests for this component" → Invokes l3-writer-agent** 🔥
- **"Analyze L3 workflow failures from last night" → Invokes l3-writer-agent** 🔥
- "Review L3 test changes including code, docs, and workflow" → Invokes l3-writer-agent
- "Create a new CI workflow" → Invokes workflow-agent
- **"Create a new agent for X" → Invokes agent-creator** 🔥
- **"Optimize this agent to reduce word count" → Invokes agent-creator** 🔥
- "Analyze this crash dump" → Invokes code-analyser
- "Find the root cause of this memory leak" → Invokes code-analyser
- "Parse these log files for errors" → Invokes code-analyser
- "Investigate this intermittent failure" → Invokes code-analyser

### Agent Selection

Copilot selects agents based on:
- The files you're working with
- Your natural language request
- The context of your current task

### Choosing Between Code-Writer-Agent, Code-Designer-Agent, and Test Writer Agents

**Use code-writer-agent when:**
- Implementing new features that include both code and tests
- Need integrated development (code → tests → docs)
- Working on complete features
- Quick L1 tests alongside code changes

**Use code-designer-agent standalone when:**
- Need comprehensive architecture documentation
- Creating design specifications before coding
- Documenting existing system design
- Complex features requiring detailed flow diagrams (>5 components)

**Use l1-writer-agent standalone when:**
- Adding tests to existing code (no feature development)
- Need extensive L1 test suite creation
- Require expert L1 test review and quality assessment
- Focus exclusively on L1 unit testing
- Batch creation of L1 tests for multiple modules

**Use l2-writer-agent standalone when:**
- Creating component-level integration tests
- Need L2 test documentation and build configuration
- Focus exclusively on component integration testing
- Adding L2 tests to existing components

**Use l2-framework-creator-agent standalone when:**
- Bootstrapping L2 test infrastructure for a brand-new component
- Need to create mock classes, MultiMock, and fixtures from scratch
- Setting up the full build scaffolding (CMakeLists.txt, src.mk, include.mk, defines.mk)
- Creating hardcopy stub headers for missing platform/OS headers

**Use l3-writer-agent standalone when:**
- Creating L3 integration test documentation
- Analyzing L3 workflow failures
- Reviewing L3 test quality and coverage
- Focus exclusively on integration testing
- Investigating test failures and trends

**Key Principle:** All specialized agents (code-designer, L1/L2/L3 writers) are fully capable standalone agents. Code-writer-agent can delegate to them or you can invoke them directly based on your task focus.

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

**Version:** 6.2  
**Created:** Oct 2024  
**Last Updated:** April 2026  
**Major Changes:** 
- v6.2: Added `l2-framework-creator-agent` for L2 test framework scaffolding (mock classes, MultiMock, fixtures, build files, hardcopy stub headers). Superset of `l2-writer-agent` for bootstrapping brand-new L2 test areas.
- v6.1: **Agent maintenance improvements** - Added agent-creator for systematic agent creation and maintenance. Optimized code-writer-agent from 7391 to 2069 words (72% reduction). Removed unused pr-label-agent and related documentation. Established 3000-word limit standard for all agents.
- v6.0: **Major restructuring** - Created new code-designer-agent for comprehensive design documentation with unified flow diagrams. Renamed story-writer-agent to code-writer-agent to better reflect its primary role as code orchestrator. Moved all design flow content to code-designer-agent to eliminate duplication. Code-writer-agent now delegates complex design work to code-designer-agent while handling code implementation, testing, and documentation directly.
- v5.4: Clarified that L1/L2/L3 writer agents are fully capable standalone agents. Updated descriptions to emphasize standalone usage alongside delegation capability. Added clear guidance on when to use agents standalone vs via code-writer-agent. Added standalone usage examples and use cases.
- v5.3: Clarified that code-writer-agent implements L1 tests directly in ~95% of cases. Updated guidance to make direct L1 implementation the default behavior rather than delegation. l1-writer-agent repositioned as rarely-needed specialist for edge cases. Added L1 Test Implementation Decision Tree and comprehensive guide.
- v5.2: Merged coding-agent capabilities into code-writer-agent. Code-writer-agent now has direct access to code implementation tools and comprehensive coding standards. Added unified design flow creation process (component-wise and data flow). Removed coding-agent to simplify agent architecture.
- v5.1: Added code-analyser agent for crash analysis, defect detection, and log analysis. Provides systematic debugging methodology and evidence-based root cause analysis capabilities.
- v5.0: Added l2-writer-agent for component-level integration test development. Updated code-writer-agent with L2 test generation capabilities. L2 tests focus on component integration (API → implementation → backend) with real component implementation and minimal mocking of external dependencies.
- v4.0: Security protection via CODEOWNERS
- v3.0: Integrated comprehensive code review capabilities into specialized agents
- v2.0: Merged L1 and L3 agents into unified writer agents
