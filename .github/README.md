# .github Directory - Documentation Guide

This directory contains GitHub-specific configurations, workflows, scripts, and agent definitions for the evo_middleware repository.

## Quick Navigation

### 📚 Implementation Guides
- **[agents/agents_impl.md](agents/agents_impl.md)** - Custom GitHub Copilot agent configurations
- **[workflows/workflows_impl.md](workflows/workflows_impl.md)** - CI/CD workflows and automation
- **[scripts/scripts_impl.md](scripts/scripts_impl.md)** - Analysis and reporting scripts

### 📋 Specific Implementation Documentation
- **[AGENT_RESTRUCTURING_V6.md](AGENT_RESTRUCTURING_V6.md)** - Agent restructuring details (V6)
- **[AGENT_USAGE_TRACKING_IMPLEMENTATION.md](AGENT_USAGE_TRACKING_IMPLEMENTATION.md)** - Agent usage tracking implementation
- **[ITERATION_TRACKING_IMPLEMENTATION_SUMMARY.md](ITERATION_TRACKING_IMPLEMENTATION_SUMMARY.md)** - Iteration tracking implementation
- **[L1_TEST_IMPLEMENTATION_GUIDE.md](L1_TEST_IMPLEMENTATION_GUIDE.md)** - L1 unit test implementation guide
- **[NIGHTLY_CODEQL_SUMMARY.md](NIGHTLY_CODEQL_SUMMARY.md)** - Nightly CodeQL analysis summary
- **[STORY_WRITER_IMPLEMENTATION_SUMMARY.md](STORY_WRITER_IMPLEMENTATION_SUMMARY.md)** - Story writer implementation details

### 🔧 Configuration Files
- **[CODEOWNERS](CODEOWNERS)** - Code ownership definitions
- **[pull_request_template.md](pull_request_template.md)** - PR template
- **[DEVELOPMENT_INSTRUCTIONS.md](DEVELOPMENT_INSTRUCTIONS.md)** - Development and testing guidelines

### 📊 Subdirectories
- **[agents/](agents/)** - Custom agent configurations (12 agents)
- **[workflows/](workflows/)** - GitHub Actions workflows (60+ workflows)
- **[scripts/](scripts/)** - Python automation scripts (30+ scripts)
- **[wiki/](wiki/)** - Wiki page templates and content
- **[pr_analysis/](pr_analysis/)** - PR analysis reports and documentation
- **[nightly_analysis/](nightly_analysis/)** - Nightly analysis reports
- **[iteration_tracking/](iteration_tracking/)** - Development iteration tracking

## Key Features

### 1. Custom GitHub Copilot Agents
Specialized agents for different development tasks:
- **code-writer-agent** - Full feature development
- **code-analyser-agent** - Crash and defect analysis
- **workflow-agent** - CI/CD management
- **l1/l2/l3-writer-agent** - Test creation at different levels

See [agents/agents_impl.md](agents/agents_impl.md) for complete details.

### 2. GitHub Actions Workflows
Comprehensive CI/CD automation:
- **PR Validation** - Code quality checks
- **L2 Testing** - Component-level tests
- **L3 Testing** - Integration tests
- **L4 Testing** - Stress and soak tests
- **Analysis** - Failure analysis, cost monitoring
- **Reporting** - Daily release reports, agent usage tracking

See [workflows/workflows_impl.md](workflows/workflows_impl.md) for complete details.

### 3. Automation Scripts
Python scripts for analysis and reporting:
- **Workflow validation** - YAML syntax checking
- **L3 failure analysis** - Trend analysis with visualizations
- **Report generation** - HTML/Markdown reports with charts
- **Cost monitoring** - Runner cost analysis
- **Wiki management** - Automated wiki updates

See [scripts/scripts_impl.md](scripts/scripts_impl.md) for complete details.

## Getting Started

### For New Contributors
1. Review the implementation guides in each subdirectory
2. Understand the agent capabilities and when to use them
3. Follow workflow patterns for CI/CD integration
4. Use scripts for analysis and reporting needs

### For Workflow Development
1. Start with [workflows/workflows_impl.md](workflows/workflows_impl.md)
2. Follow mandatory CICD runner group standards
3. Use workflow validation before committing
4. Integrate cost monitoring for new workflows

### For Agent Usage
1. Review available agents in [agents/agents_impl.md](agents/agents_impl.md)
2. Choose the appropriate agent for your task
3. Follow agent-specific PR title conventions
4. Use agent-creator for creating new agents

### For Script Development
1. Check [scripts/scripts_impl.md](scripts/scripts_impl.md) for existing scripts
2. Follow Python standards and error handling patterns
3. Integrate with workflows using documented patterns
4. Generate reports in standard formats (MD/HTML/PNG)

## Documentation Structure

### Implementation Guides (impl.md)
Each major component has an `*_impl.md` file that consolidates:
- Implementation details
- Improvements and updates
- Best practices
- Troubleshooting guidance
- Historical changes

### Component-Specific Documentation
Specialized documentation remains in respective directories:
- Workflow improvements in `workflows/`
- Script usage guides in `scripts/`
- Analysis reports in subdirectories

## Key Standards

### Mandatory Runner Configuration
**All workflows MUST use self-hosted runners:**
```yaml
jobs:
  job_name:
    runs-on:
      group: CICD  # MANDATORY
```

### Workflow Validation
**All workflow changes must pass validation:**
```bash
python3 .github/scripts/validate_workflows.py
```

### PR Title Conventions
**PRs must use prefixed titles:**
- `workflow:` - Workflow changes
- `feat:` - New features
- `fix:` - Bug fixes
- `agent:` - Agent changes

### Cost Monitoring
**Monitor runner costs to prevent unexpected charges:**
- Integrated in PR validation
- Weekly monitoring reports
- Automatic detection of GitHub-hosted runners

## Troubleshooting

### Workflow Issues
1. Check [workflows/workflows_impl.md](workflows/workflows_impl.md) for common issues
2. Run workflow validation locally
3. Review workflow logs in GitHub Actions
4. Check runner cost reports

### Agent Issues
1. Review agent documentation in [agents/agents_impl.md](agents/agents_impl.md)
2. Verify agent frontmatter configuration
3. Check agent tool permissions
4. Use agent-creator for updates

### Script Issues
1. Check [scripts/scripts_impl.md](scripts/scripts_impl.md) for usage examples
2. Verify Python dependencies
3. Check input/output formats
4. Review error messages and logs

## Maintenance

### Documentation Updates
When making changes:
1. Update the relevant `*_impl.md` file
2. Add a "Latest Update" section with date
3. Keep implementation guides consolidated
4. Avoid creating new standalone documentation files

### Workflow Changes
When modifying workflows:
1. Validate YAML syntax locally
2. Ensure CICD runner group usage
3. Add cost monitoring if needed
4. Update workflow implementation guide
5. Document changes in PR description

### Agent Updates
When creating or updating agents:
1. Use agent-creator agent for assistance
2. Follow agent standards (frontmatter, tools, size)
3. Update agents implementation guide
4. Test agent functionality

### Script Updates
When modifying scripts:
1. Follow Python standards
2. Update usage documentation
3. Test with sample data
4. Update scripts implementation guide

## Related Resources

### External Documentation
- [GitHub Actions Documentation](https://docs.github.com/en/actions)
- [GitHub Copilot Documentation](https://docs.github.com/en/copilot)
- [YAML Syntax](https://yaml.org/spec/1.2/spec.html)

### Internal References
- Repository README for project overview
- Component documentation in main repository
- Test documentation in evo_tools/

## Contact

For questions or issues:
- Create an issue in the repository
- Use appropriate agent for automated assistance
- Review implementation guides first

---

**Last Updated:** 2026-03-08
**Maintained By:** Workflow and development teams
