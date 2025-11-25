# evo_middleware 

## CI/CD Workflows

This repository includes intelligent conditional workflow execution to optimize CI/CD run times:

- **Smart triggering** based on file changes (YAML-only, L1-only, L3-only, or full runs)
- **Pass-through jobs** for skipped workflows to maintain validation structure
- **Reduced run times** of 50-95% for targeted changes

📖 **[Learn more about Conditional Workflow Execution](./.github/CONDITIONAL_WORKFLOW_EXECUTION.md)**

### Related Documentation

- [Conditional Workflow Execution](./.github/CONDITIONAL_WORKFLOW_EXECUTION.md) - Smart workflow triggering details
- [Workflow Analysis](./.github/README_WORKFLOW_ANALYSIS.md) - L3 failure analysis tools
- [DocAgent](./.github/README_NIGHTLY_ANALYSIS.md) - Automated verification of L1/L3 test documentation
- [Iteration Tracking Agent](./.github/README_ITERATION_TRACKING.md) - Track issues across iterations with completion and PR statistics
