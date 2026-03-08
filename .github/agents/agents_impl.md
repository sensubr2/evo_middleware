# Agent Implementation Guide

This document consolidates all implementation details, improvements, and best practices for GitHub Copilot custom agents in the evo_middleware repository.

---

## Overview

The evo_middleware repository uses custom GitHub Copilot agents to provide specialized expertise for different aspects of development and maintenance. Each agent has specific capabilities and follows consistent standards.

## Available Agents

### 1. code-writer-agent
- **Purpose:** End-to-end feature development from requirements to production
- **Capabilities:** Full feature implementation, code generation, test integration
- **File:** `code-writer-agent.md`

### 2. code-analyser-agent
- **Purpose:** Crash analysis, defect detection, and log analysis
- **Capabilities:** Debugging, error analysis, diagnostic interpretation
- **File:** `code-analyser-agent.md`

### 3. code-designer-agent
- **Purpose:** Design documentation with unified flow diagrams
- **Capabilities:** Architecture design, data flow diagrams, component documentation
- **File:** `code-designer-agent.md`

### 4. doc-gen
- **Purpose:** Documentation generation for L2 tests
- **Capabilities:** Test documentation, API documentation
- **File:** `doc-gen.md`

### 5. l1-writer-agent
- **Purpose:** L1 unit test creation and maintenance
- **Capabilities:** Unit test generation, test coverage
- **File:** `l1-writer-agent.md`

### 6. l2-writer-agent
- **Purpose:** L2 component test creation and maintenance
- **Capabilities:** Component testing, integration testing
- **File:** `l2-writer-agent.md`

### 7. l3-writer-agent
- **Purpose:** L3 system test creation and maintenance
- **Capabilities:** System testing, end-to-end testing
- **File:** `l3-writer-agent.md`

### 8. workflow-agent
- **Purpose:** GitHub Actions workflow management and optimization
- **Capabilities:** CI/CD pipeline design, workflow troubleshooting, cost optimization
- **File:** `workflow-agent.md`

### 9. agent-creator
- **Purpose:** Creating and upgrading custom agents
- **Capabilities:** Agent configuration, standards enforcement, agent maintenance
- **File:** `agent-creator.md`

### 10. style-guide
- **Purpose:** Code style standards and guidelines
- **File:** `style-guide.md`

### 11. build-config
- **Purpose:** Build configuration for L2 tests
- **File:** `build-config.md`

## Agent Standards

### Frontmatter Requirements
All agent files must include YAML frontmatter:
```yaml
---
name: agent-name
description: Brief description of agent capabilities
tools: ['view', 'create', 'edit', 'bash']
---
```

### PR Title Prefixes
Agents must document required PR title prefixes:
- `agent:` - for agent configuration changes
- `feat:` - for new features
- `fix:` - for bug fixes
- `workflow:` - for workflow changes

### Size Limits
- Agents should be concise and focused
- Use clear, actionable instructions
- Avoid redundancy with other agents

## Agent Interactions

Agents can invoke other agents as sub-agents:
- **code-writer-agent** can invoke design, test, and workflow agents
- **workflow-agent** provides specialized workflow expertise
- **agent-creator** maintains all agent configurations

## Best Practices

1. **Single Responsibility:** Each agent has one clear purpose
2. **Tool Selection:** Only include tools needed for agent's role
3. **Clear Instructions:** Provide step-by-step guidance
4. **Examples:** Include concrete examples where helpful
5. **Cross-References:** Link to related agents and documentation

## Maintenance

- Agent configurations are stored in `.github/agents/`
- All agents follow consistent formatting and structure
- agent-creator agent helps maintain consistency
- Regular reviews ensure agents stay current with repository needs

---

## Latest Update: Agent Restructuring V6 (2026-03)

### Key Improvements
- Consolidated agent documentation structure
- Standardized frontmatter across all agents
- Improved agent interaction patterns
- Enhanced documentation clarity

### Changes Applied
- Created unified implementation guide
- Removed redundant documentation files
- Consolidated quickstart and readme content
- Established clear agent hierarchy

---

---

## Historical Implementation Details (Consolidated 2026-03-08)

### Agent Analysis System

**Original File:** AGENT_ANALYSIS_COMPLETE.md

The agent analysis system provides comprehensive tracking and reporting of agent activities:

**Features:**
- Agent usage statistics tracking
- Workflow execution metrics
- Performance analysis
- Success/failure tracking
- Historical trend analysis

**Implementation:**
- Integrated into `agent_usage_tracking.yml` workflow
- Data collection from workflow runs
- Automated reporting
- Wiki integration for visibility

### Code Designer Agent

**Implementation File:** `code_designer_agent_implementation.md` (located in this directory)

The Code Designer Agent implementation is maintained in a separate file due to its extensive documentation.

**See:** `.github/agents/code_designer_agent_implementation.md` for complete implementation history including:
- EPIC-based RST documentation implementation
- Path updates and directory structure changes
- Design document workflows
- Use case organization and API specifications
- Component and data flow diagrams

**Summary:**
The Code Designer Agent assists with:
- Architecture design decisions
- Code structure planning
- Design pattern recommendations
- Component interaction design
- Best practice enforcement
- EPIC-based documentation generation

**Capabilities:**
- Semantic code understanding
- Pattern recognition
- Design review and suggestions
- Integration with development workflows
- RST document generation and management

### Agent Best Practices

Based on consolidated implementations:

1. **Documentation:** All agent activities should be documented
2. **Metrics:** Track usage and success rates
3. **Integration:** Coordinate with workflow system
4. **Reporting:** Regular summary reports
5. **Continuous Improvement:** Learn from patterns and failures

---

