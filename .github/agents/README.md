# Custom GitHub Copilot Agents for evo_middleware

This directory contains custom GitHub Copilot agent configurations for the evo_middleware repository. These agents provide specialized expertise for different aspects of development and maintenance.

## Available Agents

### 📖 story-writer-agent.md
**Purpose:** End-to-end feature development from requirements to production

**Expertise:**
- Requirements analysis and clarification
- Design documentation with architecture diagrams (RST format)
- Code implementation (orchestrates coding-agent)
- CodeQL security analysis
- L1 unit test creation (orchestrates l1-unittest-agent)
- L1 test documentation generation
- L3 integration test creation
- L3 test documentation generation
- CI/CD workflow integration (orchestrates workflow-agent)

**Use When:** Implementing complete features from user stories, creating comprehensive design docs with tests, or coordinating full development lifecycle

**Note:** This is an orchestrator agent that delegates to specialized agents (coding, testing, workflow) while handling design documentation and overall coordination.

---

### 🔧 coding-agent.md
**Purpose:** C/C++ coding tasks in the evo_middleware repository

**Expertise:**
- C/C++ best practices and coding standards
- Repository structure and organization
- Memory management and resource handling
- Code quality and maintainability
- Integration with existing codebase

**Use When:** Writing or modifying C/C++ code in any part of the repository

---

### 🔍 review-agent.md
**Purpose:** Thorough code reviews of C/C++ code

**Expertise:**
- Code quality and correctness
- Security vulnerability detection
- Performance considerations
- Memory safety and resource management
- Middleware-specific concerns
- Testing and maintainability

**Use When:** Reviewing pull requests or code changes

---

### 🧪 l1-unittest-agent.md
**Purpose:** L1 (Level 1) unit test generation using Google Test/Mock

**Expertise:**
- Google Test (GTest) framework
- Google Mock (GMock) framework
- Comprehensive test coverage (positive, negative, edge cases)
- Test organization and documentation
- Mocking and stubbing best practices

**Use When:** Creating or maintaining unit tests for C code

**Reference:** Based on `evo_tools/prompts/L1_UnitTest_MetaPrompt.md`

---

### 📝 l1-documentation-agent.md
**Purpose:** L1 (Level 1) test documentation generation in reStructuredText format

**Expertise:**
- reStructuredText (.rst) formatting and syntax
- Test documentation structure and organization
- Google Test framework test case extraction
- Parameterized test suite documentation
- Documentation tables and formatting standards

**Use When:** Generating or updating test documentation for L1 unit tests

**Reference:** Based on `evo_tools/prompts/L1_Doc_Gen_Meta_Prompt.md`

---

### 📊 l3-workflow-agent.md
**Purpose:** L3 (Level 3) workflow failure analysis

**Expertise:**
- GitHub Actions workflow analysis
- Failure classification (continuous vs intermittent)
- Project-based grouping (Tataplay, Bein)
- Trend analysis and reporting
- Root cause investigation

**Use When:** Analyzing L3_DailyRun workflow failures or integration test issues

**Reference:** Based on `.github/scripts/README_L3_FAILURE_ANALYSIS.md`

---

### 📝 l3-documentation-agent.md
**Purpose:** L3 (Level 3) test documentation generation, review, and maintenance

**Expertise:**
- RST (reStructuredText) format documentation
- L3 test suite documentation structure
- Test case documentation best practices
- Documentation format validation
- Integration test documentation standards
- Creating comprehensive test descriptions

**Use When:** Creating, reviewing, or updating L3 test documentation in RST format

**Reference:** Based on existing L3 documentation in `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/*/docs/`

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

## How to Use These Agents

### With GitHub Copilot

When working in the repository, GitHub Copilot will automatically detect and use the appropriate agent based on your task. You can also explicitly invoke an agent by mentioning its purpose in your request.

**Examples:**
- "Implement this feature from the user story" → Invokes story-writer-agent
- "Create design documentation with flow diagrams" → Invokes story-writer-agent
- "Review this code change" → Invokes review-agent
- "Generate unit tests for this function" → Invokes l1-unittest-agent
- "Generate test documentation for this test file" → Invokes l1-documentation-agent
- "Analyze L3 workflow failures" → Invokes l3-workflow-agent
- "Document this L3 test suite" → Invokes l3-documentation-agent
- "Create a new CI workflow" → Invokes workflow-agent
- "Assign labels to this PR" → Invokes pr-label-agent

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

### Updating Agents

When updating agent configurations:
1. Review the current agent to understand its purpose
2. Make targeted improvements based on feedback
3. Test the updated agent behavior
4. Document significant changes

### Adding New Agents

To add a new agent:
1. Create a new `.md` file in this directory
2. Follow the standard agent structure with YAML frontmatter
3. Define clear purpose and expertise
4. List appropriate tools
5. Provide detailed instructions
6. Update this README

## Integration with Repository

These agents complement existing documentation and tools:

- **L1 Prompts** (`evo_tools/prompts/`): Source material for L1 unit testing and documentation
- **L3 Scripts** (`.github/scripts/`): Tools for L3 workflow analysis
- **L3 Test Docs** (`evo_tools/droid/application/java/src/com/nds/droid/app/testcases/*/docs/`): L3 test documentation examples
- **Workflows** (`.github/workflows/`): GitHub Actions configurations

## Feedback and Improvements

If you find ways to improve these agents:
1. Test your improvements
2. Document the enhancement
3. Submit a pull request
4. Update related documentation

## Related Documentation

- [GitHub Copilot Custom Agents Documentation](https://docs.github.com/en/copilot/concepts/agents/coding-agent/about-custom-agents)
- [L1 Unit Test Meta Prompt](../../evo_tools/prompts/L1_UnitTest_MetaPrompt.md)
- [L1 Doc Gen Meta Prompt](../../evo_tools/prompts/L1_Doc_Gen_Meta_Prompt.md)
- [L3 Failure Analysis README](../scripts/README_L3_FAILURE_ANALYSIS.md)
- [DocAgent Summary](../DOCAGENT_SUMMARY.md)
- [Workflow Analysis Overview](../README_WORKFLOW_ANALYSIS.md)

---

**Version:** 1.1  
**Created:** October 2025  
**Last Updated:** November 2025
