# CODEOWNERS Setup for evo_middleware

## Overview

This repository uses GitHub's CODEOWNERS feature to protect critical directories and enforce code review requirements.

## Protected Directories

### `.github/agents/`

The `.github/agents/` directory contains custom GitHub Copilot agent configurations. These agents provide specialized expertise for different aspects of development and maintenance. Changes to agent configurations can significantly impact development workflows and should be carefully reviewed.

**Protection Level:** Requires approval from `@synamedia-evo-sw/evo_middleware-admins`

**Rationale:**
- Agent configurations control automated workflows and code generation
- Incorrect agent prompts could lead to security vulnerabilities or incorrect code
- Agent behavior affects all developers using GitHub Copilot in this repository
- Maintaining high-quality agent configurations ensures consistent development standards

## How CODEOWNERS Works

1. **Automatic Review Requests:** When a pull request modifies files in a protected directory, the designated owners are automatically requested for review.

2. **Required Reviews:** Repository administrators can configure branch protection rules to require CODEOWNERS approval before merging.

3. **Pattern Matching:** The CODEOWNERS file uses gitignore-style patterns to match file paths. The last matching pattern takes precedence.

## Configuring CODEOWNERS

### File Location

The CODEOWNERS file can be placed in one of three locations:
- Root of the repository: `/CODEOWNERS`
- `.github/` directory: `/.github/CODEOWNERS` (current location)
- `docs/` directory: `/docs/CODEOWNERS`

### Syntax

```
# Comments start with #
/path/to/directory/ @team-name
/path/to/file.txt @username1 @username2
*.js @frontend-team
```

### Teams vs Individual Users

The current configuration uses:
```
/.github/agents/ @synamedia-evo-sw/evo_middleware-admins
```

If the team doesn't exist or you need to specify individual users instead:
```
/.github/agents/ @username1 @username2
```

## Updating CODEOWNERS

To modify ownership rules:

1. Edit `.github/CODEOWNERS`
2. Update patterns or owners as needed
3. Create a pull request (this change itself may require review)
4. Once merged, the new rules take effect immediately

## Branch Protection Requirements

For CODEOWNERS to enforce required reviews:

1. Go to repository Settings → Branches
2. Add or edit a branch protection rule for `main` or target branch
3. Enable "Require a pull request before merging"
4. Enable "Require review from Code Owners"
5. Save the rule

## Testing CODEOWNERS

To test if CODEOWNERS is working:

1. Create a branch with changes to `.github/agents/`
2. Open a pull request
3. Verify that the designated owners are automatically requested for review
4. If branch protection is enabled, verify that the PR cannot be merged without their approval

## Troubleshooting

### Owners Not Requested for Review

**Possible Causes:**
- Team name is incorrect or doesn't exist
- User has not accepted the repository invitation
- Pattern doesn't match the modified files
- CODEOWNERS file has syntax errors

**Solutions:**
- Verify team/user names in GitHub organization settings
- Check that patterns use correct syntax (forward slashes, wildcards)
- Validate CODEOWNERS file format

### Cannot Merge Despite Approval

**Possible Causes:**
- Branch protection requires additional checks
- Multiple CODEOWNERS patterns apply
- Status checks have not passed

**Solutions:**
- Review all branch protection requirements
- Ensure all required reviews and checks are complete

## Best Practices

1. **Keep It Simple:** Start with broad patterns and refine as needed
2. **Document Rationale:** Add comments explaining why directories are protected
3. **Regular Reviews:** Periodically review and update ownership assignments
4. **Team Alignment:** Ensure teams and individuals are aware of their responsibilities
5. **Test Changes:** Always test CODEOWNERS changes in a pull request before merging

## References

- [GitHub CODEOWNERS Documentation](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-code-owners)
- [Branch Protection Rules](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches/about-protected-branches)
- [Custom Agents README](.github/agents/README.md)

## Version History

- **v1.0** (2025-11-19): Initial CODEOWNERS setup protecting `.github/agents/` directory

---

**Maintained by:** Repository Administrators  
**Last Updated:** 2025-11-19
