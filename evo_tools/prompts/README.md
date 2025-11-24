# Meta Prompts for evo_middleware

This directory contains meta prompts used by various agents in the evo_middleware repository for automated code and documentation generation.

## Overview

Meta prompts are comprehensive instruction sets that guide AI agents in performing specific tasks with consistency and quality. Each meta prompt defines standards, workflows, and best practices for a particular type of generation task.

## Available Meta Prompts

### L1 Test Generation and Documentation

#### 1. L1_UnitTest_MetaPrompt.md
**Purpose:** Generate comprehensive C unit tests using Google Test (GTest) and Google Mock (GMock)

**Used by:** l1-writer-agent (unified L1 agent)

**Key Features:**
- Unit test generation for L1 components
- GTest/GMock framework usage
- Mock object creation
- Test case structure and organization

#### 2. L1_Doc_Gen_Meta_Prompt.md
**Purpose:** Generate test documentation summaries in reStructuredText format for C++ test files

**Used by:** l1-writer-agent (unified L1 agent)

**Key Features:**
- RST format documentation
- Test case summary tables
- Parameterized test handling
- Equal-width table formatting

#### 3. L1_MockGen_Meta_Prompt.md
**Purpose:** Generate mock implementations for C/C++ interfaces

**Used by:** l1-writer-agent (unified L1 agent)

**Key Features:**
- GMock-based mock generation
- Interface analysis
- Mock method implementation
- Helper function creation

### L3 Test Documentation

#### 4. L3_Doc_Gen_Meta_Prompt.md
**Purpose:** Generate and maintain comprehensive L3 (integration test) documentation in RST format

**Path:** `evo_tools/prompts/L3_Doc_Gen_Meta_Prompt.md`

**Used by:** l3-writer-agent (unified L3 agent)

**Key Features:**
- PR-aware documentation generation
- 5-section documentation structure (Header, Overview, Suite Details, Summary, Detailed)
- Surgical updates to existing documentation
- index.rst management for multi-test suites
- Java test file analysis and extraction
- RST table formatting guidelines

**Documentation Structure:**
1. Document Header with Table of Contents
2. Overview Section
3. Test Suite Details (Overview + Configuration Table)
4. Test Cases Summary Table
5. Detailed Test Cases (one section per test)

## Usage

### For Agent Developers

When creating or updating an agent that performs generation tasks:

1. **Reference the appropriate meta prompt** in your agent configuration
2. **Instruct the agent to follow** the meta prompt guidelines
3. **Include the meta prompt path** in the agent's instructions

Example (from l3-writer-agent.md):
```markdown
**ALWAYS** refer to and follow the comprehensive meta prompt at:
`evo_tools/prompts/L3_Doc_Gen_Meta_Prompt.md`
```

### For Direct Use

Meta prompts can also be used directly when prompting AI models for generation tasks:

1. **Read the meta prompt** to understand requirements and structure
2. **Provide the meta prompt** as context to the AI model
3. **Include specific inputs** (test files, PR changes, etc.)
4. **Request generation** following the meta prompt guidelines

## Meta Prompt Structure

Each meta prompt typically includes:

### 1. Purpose and Context
- What the meta prompt is for
- Input types expected
- Output format required

### 2. Structure and Format Requirements
- Detailed structure specifications
- Format examples
- Syntax requirements

### 3. Workflow and Process
- Step-by-step generation workflow
- Decision trees for different scenarios
- Validation procedures

### 4. Best Practices
- Formatting guidelines
- Content quality standards
- Common patterns and conventions

### 5. Examples and References
- Example outputs
- Reference files in repository
- Good vs. bad examples

### 6. Quality Checklist
- Validation criteria
- Required elements
- Success criteria

## Integration with Agents

### Agent Configuration Files

Agents are defined in `.github/agents/` directory. Each agent:

1. **References a meta prompt** for detailed instructions
2. **Has access to tools** (view, create, edit, bash)
3. **Follows workflows** defined in the meta prompt
4. **Maintains quality** using checklists from the meta prompt

### Workflow

The typical agent workflow when processing a PR:

1. **PR Changes Detected** - New/modified test files identified
2. **Agent Invoked** - l3-writer-agent is called
3. **Reads Meta Prompt** - Agent loads comprehensive guidelines
4. **Analyzes Context** - Determines what documentation is needed
5. **Follows Workflow** - Executes create or update process
6. **Generates/Updates** - Creates or modifies RST files
7. **Validates** - Checks quality using checklist
8. **Completes** - Commits documentation to PR

## L3 Documentation Workflow Example

When a PR adds new L3 test files:

1. **l3-writer-agent** is invoked
2. Agent reads **L3_Doc_Gen_Meta_Prompt.md**
3. Agent analyzes PR changes to identify test files
4. Agent determines if it's a new suite or update to existing
5. Agent follows appropriate workflow from meta prompt
6. Agent generates/updates RST documentation
7. Agent validates using quality checklist
8. Documentation is committed to PR

## Contributing

### Adding a New Meta Prompt

When adding a new meta prompt:

1. **Follow existing structure** from other meta prompts
2. **Include comprehensive guidelines** for the generation task
3. **Provide clear examples** and references
4. **Define validation criteria** and quality standards
5. **Update this README** with the new meta prompt details

### Updating Existing Meta Prompts

When updating a meta prompt:

1. **Maintain backward compatibility** where possible
2. **Update version/date** in related agent files
3. **Test with the associated agent** to ensure it works
4. **Document changes** in PR description
5. **Update examples** if structure changes

## Related Documentation

- **Agent Configurations:** `.github/agents/`
- **L1 Test Documentation:** `evo_tools/L1Tests/docs/`
- **L3 Test Documentation:** `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/[Suite]/docs/`
- **Workflow Files:** `.github/workflows/`

## Questions and Support

For questions about meta prompts or agents:

1. Review the meta prompt documentation
2. Check existing examples in the repository
3. Review agent configuration files
4. Consult with the evo_middleware team

---

**Last Updated:** November 2025  
**Maintained by:** evo_middleware team
