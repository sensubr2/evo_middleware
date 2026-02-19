# Agent Restructuring: Code-Designer-Agent and Code-Writer-Agent

## Overview

This document explains the major agent restructuring implemented in v6.0, where we created a new code-designer-agent and renamed story-writer-agent to code-writer-agent.

## Problem Statement

The original requirements were:
1. Create a new agent called code-designer-agent for design flow
2. Extract design flow content from story-writer-agent to eliminate duplication
3. Make code-designer-agent usable both standalone and via delegation
4. Rename story-writer-agent to code-writer-agent

## Solution Implemented

### 1. Created code-designer-agent

**Purpose:** Specialized agent for comprehensive design documentation with unified flow diagrams

**Key Features:**
- Unified two-phase design flow approach
  - Phase 1: Component-wise (structural) flow
  - Phase 2: Data flow (operational) flow
- reStructuredText (.rst) formatting
- ASCII Art, PlantUML, and Mermaid syntax support
- Comprehensive design templates
- Design review checklists
- Quality standards

**Usage Modes:**
- **Standalone:** For design-only work, documentation projects, architecture reviews
- **Delegated:** Called by code-writer-agent during feature development

**Example Invocations:**
```
Standalone:
- "Create comprehensive design documentation for authentication module"
- "Generate architecture diagrams with component-wise and data flow"
- "Document the design of existing caching system"

Via Delegation:
- code-writer-agent delegates when feature requires comprehensive design docs
```

### 2. Renamed story-writer-agent to code-writer-agent

**Rationale:**
- More accurate name reflecting its primary role as code orchestrator
- Removed "story" prefix which was too specific
- Better aligns with actual responsibilities (code + tests + integration)

**Changes Made:**
- File renamed: `story-writer-agent.md` → `code-writer-agent.md`
- Agent name updated: `story-writer-agent` → `code-writer-agent`
- Description updated to emphasize code orchestration
- Removed PR prefix "story:" (not applicable anymore)
- Design flow content moved to code-designer-agent
- Added code-designer-agent to tools list

### 3. Eliminated Content Duplication

**Before:**
- story-writer-agent contained full design flow documentation
- Detailed component-wise and data flow specifications embedded
- Over 100 lines of design flow content mixed with code implementation

**After:**
- code-designer-agent contains ALL design flow content
- code-writer-agent references code-designer-agent for design
- Clear delegation pattern established
- No duplication of design specifications

**Content Removed from code-writer-agent:**
- Full design document structure template
- Phase 1 & Phase 2 flow specifications
- Component diagram guidelines
- Sequence diagram specifications
- Detailed flow diagram requirements

**Content Added to code-writer-agent:**
- Simple delegation guidance
- When to use code-designer-agent
- When to create simple designs directly

## Agent Roles After Restructuring

### code-designer-agent 📐

**Primary Role:** Design documentation specialist

**Responsibilities:**
- Create comprehensive design documentation
- Generate component-wise (structural) flow diagrams
- Generate data flow (operational) diagrams
- Ensure design quality and consistency
- Provide design review and validation

**Use When:**
- Complex features requiring detailed architecture documentation
- Features with >5 components
- Need comprehensive flow diagrams
- Design-first development approach
- Documenting existing system architecture

**Does NOT Do:**
- Code implementation
- Test generation
- Security analysis
- CI/CD integration

### code-writer-agent 💻

**Primary Role:** Code implementation orchestrator

**Responsibilities:**
- Requirements analysis
- Code implementation (C/C++)
- L1 unit test creation (direct)
- L2/L3 test coordination
- Security analysis (CodeQL)
- CI/CD workflow integration
- Delegates design to code-designer-agent (when needed)

**Use When:**
- Implementing features with code + tests
- End-to-end feature development
- Quick implementations with basic design
- Integrated development workflow

**Delegates To:**
- code-designer-agent for complex design documentation
- l1-writer-agent for specialized L1 testing (rare)
- l2-writer-agent for L2 component tests
- l3-writer-agent for L3 integration tests
- workflow-agent for CI/CD modifications

## Usage Patterns

### Pattern 1: Design-First Development

```
1. User: "I need to implement authentication feature"
2. code-designer-agent: Creates comprehensive design doc with flow diagrams
3. Review design documentation
4. code-writer-agent: Implements feature based on design
5. code-writer-agent: Creates tests and integrates
```

### Pattern 2: Rapid Development (Simple Features)

```
1. User: "Add config validation function"
2. code-writer-agent: Creates simple design inline
3. code-writer-agent: Implements code
4. code-writer-agent: Creates L1 tests directly
5. Done
```

### Pattern 3: Integrated Development (Complex Features)

```
1. User: "Implement new caching system"
2. code-writer-agent: Analyzes requirements
3. code-writer-agent: Delegates to code-designer-agent for design
4. code-designer-agent: Creates comprehensive design with flow diagrams
5. code-writer-agent: Reviews design
6. code-writer-agent: Implements code based on design
7. code-writer-agent: Creates L1 tests directly
8. code-writer-agent: Delegates L2 tests to l2-writer-agent
9. code-writer-agent: Integrates everything
```

### Pattern 4: Design-Only Work

```
1. User: "Document the architecture of the storage module"
2. code-designer-agent: Analyzes existing code
3. code-designer-agent: Creates design documentation
4. code-designer-agent: Generates flow diagrams
5. Done (no code changes)
```

## Decision Tree

```
Need to work on a feature?
│
├─ Need comprehensive design documentation?
│  ├─ YES, complex feature (>5 components)
│  │  └─ Use code-designer-agent (standalone or via code-writer)
│  │
│  └─ NO, simple feature
│     └─ Use code-writer-agent (creates simple design inline)
│
├─ Need to implement code?
│  └─ Use code-writer-agent
│     ├─ Delegates design if complex
│     ├─ Implements code
│     └─ Creates tests
│
└─ Design-only documentation?
   └─ Use code-designer-agent (standalone)
```

## Benefits of This Restructuring

### 1. Clear Separation of Concerns
- Design expertise in one place (code-designer-agent)
- Code implementation expertise in another (code-writer-agent)
- Each agent focuses on what it does best

### 2. No Content Duplication
- Design flow specifications exist only in code-designer-agent
- Easier to maintain and update
- Consistent design guidance across all uses

### 3. Flexible Usage Models
- Both agents can be used standalone
- Both agents can work together
- Users choose based on task

### 4. Better Agent Names
- "code-writer" more accurately reflects implementation focus
- "code-designer" clearly indicates design focus
- Names are self-explanatory

### 5. Scalability
- Design capabilities can evolve independently
- Code implementation can evolve independently
- Easier to add new design patterns or coding standards

### 6. Clearer Delegation
- code-writer-agent knows when to delegate design
- Simple decision criteria (complexity, # of components)
- No confusion about responsibilities

## Migration Guide

### For Users of story-writer-agent

**Old Way:**
```
"Implement feature X" → story-writer-agent
```

**New Way:**
```
"Implement feature X" → code-writer-agent
```

The agent name changed, but the workflow is the same!

### For Design-Focused Work

**Old Way:**
```
"Create design for feature X" → story-writer-agent
```

**New Way (Better):**
```
"Create design for feature X" → code-designer-agent
```

Now you get a specialized design agent!

### For Complex Features

**Old Way:**
```
"Implement complex feature X" → story-writer-agent
(design embedded in one agent)
```

**New Way (Better):**
```
"Implement complex feature X" → code-writer-agent
(delegates to code-designer-agent for comprehensive design)
```

Better separation of concerns!

## Examples

### Example 1: Authentication Feature (Complex)

**Request:** "Implement OAuth2 authentication with token refresh"

**Workflow:**
1. code-writer-agent analyzes requirements
2. code-writer-agent delegates to code-designer-agent
3. code-designer-agent creates:
   - Component-wise diagram (auth module, token service, refresh handler)
   - Data flow diagram (authentication flow, token lifecycle)
   - API specifications
4. code-writer-agent reviews design
5. code-writer-agent implements code
6. code-writer-agent creates L1 tests
7. code-writer-agent coordinates L2/L3 tests
8. Complete

### Example 2: Config Validator (Simple)

**Request:** "Add input validation for config file"

**Workflow:**
1. code-writer-agent analyzes requirements
2. code-writer-agent creates simple design inline
3. code-writer-agent implements function
4. code-writer-agent creates L1 tests directly
5. Complete

### Example 3: Architecture Documentation (Design-Only)

**Request:** "Document the design of the network protocol handler"

**Workflow:**
1. code-designer-agent analyzes existing code
2. code-designer-agent creates design documentation
3. code-designer-agent generates component diagram
4. code-designer-agent generates data flow diagram
5. code-designer-agent adds API specifications
6. Complete (no code changes)

## Summary

The v6.0 restructuring creates a cleaner, more maintainable agent architecture:

- **code-designer-agent**: Design documentation specialist (new)
- **code-writer-agent**: Code implementation orchestrator (renamed)

Both agents can work standalone or together, providing flexibility for different workflows while eliminating content duplication and clarifying responsibilities.

---

**Version:** 6.0  
**Date:** February 2025  
**Impact:** All users should now use code-writer-agent instead of story-writer-agent for code development tasks. Use code-designer-agent for design-focused work.
