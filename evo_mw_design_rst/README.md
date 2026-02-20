# Design Documentation

This directory contains EPIC-based design documentation for the evo_middleware project.

## Structure

All design documents are organized by EPIC (Epic ticket) numbers:

```
evo_mw_design_rst/
├── README.md                    # This file
├── EPIC-SAMPLE.rst              # Sample EPIC design document
└── EPIC-XXX.rst                 # EPIC-specific design documents
```

## EPIC-Based Documentation

### What is EPIC-Based Documentation?

Each EPIC represents a collection of related features or use cases. Instead of creating separate design documents for each feature, we consolidate all related documentation under a single EPIC document.

### Benefits

1. **Better Organization**: Related features are documented together
2. **Easier Maintenance**: Single source of truth for an EPIC
3. **Improved Context**: Developers can see how use cases relate to each other
4. **Reduced Duplication**: Common elements are documented once

### Document Structure

Each EPIC document follows this structure:

1. **Overview**: Brief description of the EPIC
2. **Use Cases**: List of all use cases (listed first as per requirement)
3. **Use Case Details**: For each use case:
   - API Specification
   - Component Flow Diagram (structural view)
   - Data Flow Diagram (operational view)
   - Design Details
4. **Common Design Elements**: Shared components and data structures
5. **Implementation Details**: File structure and error handling
6. **Testing Strategy**: L1/L2/L3 testing approaches
7. **Security Considerations**: Security requirements and concerns
8. **Dependencies**: Build and runtime dependencies
9. **References**: External documentation and standards

## Creating New EPIC Documents

When creating a PR, the PR title should contain the EPIC number:

- Format: `feat: [EPIC-123] Description` or `EPIC-123: Description`
- The code-designer-agent will extract the EPIC number
- Check if `evo_mw_design_rst/EPIC-123.rst` exists
- If it exists, append new use case
- If it doesn't exist, create new document

## Appending to Existing EPICs

When adding a new use case to an existing EPIC:

1. Add the use case to the "Use Cases" section at the top
2. Add the detailed design in the "Use Case Details" section
3. Update common elements if needed
4. Update version number and date in document metadata
5. Maintain consistent formatting

## Template

See `EPIC-SAMPLE.rst` for a complete example following all requirements:
- Use cases listed first
- API specifications for each use case
- Component flow diagrams (structural)
- Data flow diagrams (operational)
- Common design elements

## Diagram Guidelines

### Component Flow Diagram
Shows the structural relationships between components:
```
[Component A] ---> [Component B]
     |                  |
     v                  v
[Component C] <--- [Component D]
```

### Data Flow Diagram
Shows the temporal sequence of operations:
```
User -> ComponentA: Request(data)
ComponentA -> ComponentB: Process(data)
ComponentB -> ComponentC: Validate(data)
ComponentC --> ComponentB: Result
ComponentB --> ComponentA: ProcessedData
ComponentA --> User: Response
```

## Requirements

Per the project requirements:
1. ✅ One .rst file per EPIC (not per feature)
2. ✅ Extract EPIC number from PR title
3. ✅ List use cases first in the document
4. ✅ Provide API and data flow diagrams for each use case

## Contact

For questions about the design documentation process, refer to:
- `.github/agents/code-designer-agent.md` - Agent instructions
- `EPIC-SAMPLE.rst` - Complete example document
