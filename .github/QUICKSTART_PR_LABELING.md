# PR Label Agent - Quick Start Guide

## Overview

The PR Label Agent automatically assigns appropriate labels to pull requests based on intelligent analysis of:
- PR title and keywords
- PR description content
- Changed files and their paths
- File types and patterns

The agent only assigns labels to PRs that currently have **no labels**, ensuring it never overrides manual label assignments.

## Features

- **🤖 Automatic Labeling**: Triggered on PR open, reopen, or ready for review
- **🔍 Smart Analysis**: Multi-dimensional content analysis (title, description, files)
- **🏷️ Multi-Label Support**: Assigns type, component, and priority labels
- **✅ Safe by Default**: Only labels PRs with no existing labels
- **🧪 Dry Run Mode**: Test label assignment without actually applying them
- **📊 Detailed Logging**: Clear output showing analysis reasoning

## How It Works

### Label Detection Logic

#### 1. Type Labels (from PR title/description)
- **bug**: Keywords like "fix", "bug", "issue", "error", "crash"
- **feature**: Keywords like "feat", "feature", "add", "new", "implement"
- **enhancement**: Keywords like "enhance", "improve", "update", "upgrade"
- **documentation**: Keywords like "doc", "docs", "documentation", "readme"
- **test**: Keywords like "test", "testing", "unittest"
- **refactor**: Keywords like "refactor", "cleanup", "restructure"
- **security**: Keywords like "security", "vulnerability", "CVE"
- **performance**: Keywords like "perf", "performance", "optimize"

#### 2. Component Labels (from changed files)
- **HAL**: Files in `HAL/` directory
- **core**: Files in `core/` directory
- **engine**: Files in `engine/` directory
- **network**: Files in `network/` directory
- **security**: Files in `security/` directory
- **player**: Files in `player/` directory
- **metadata**: Files in `metadata/` directory
- **system**: Files in `system/` directory

Component labels are assigned when ≥30% of changed files are in that component's directory.

#### 3. Special Type Labels (from file patterns)
- **documentation**: `.md` files, `docs/` directory, README files
- **test**: Files containing "test" in name/path, `test/` directories
- **workflow**: Files in `.github/workflows/`, `.yml`, `.yaml` files
- **tooling**: Files in `scripts/`, `.sh`, `.py` script files

#### 4. Priority Labels (from PR title/description)
- **priority:high**: Keywords like "urgent", "critical", "high priority", "blocker", "hotfix"
- **priority:medium**: Keywords like "medium priority", "important"
- **priority:low**: Keywords like "low priority", "nice to have", "minor"

#### 5. Status Labels
- **work-in-progress**: Assigned to draft PRs or titles with "WIP"
- **breaking-change**: Description mentions "BREAKING CHANGE"

## Usage

### Automatic Mode (Default)

The workflow automatically runs when:
- A new PR is opened
- A PR is reopened
- A draft PR is marked as ready for review

No action needed - labels are assigned automatically!

### Manual Mode

#### Using GitHub Actions UI

1. Go to **Actions** tab in the repository
2. Select **Auto Label PRs** workflow
3. Click **Run workflow**
4. Enter:
   - **pr_number**: The PR number to label
   - **dry_run**: (optional) Check to test without applying labels
5. Click **Run workflow**

#### Using GitHub CLI

```bash
# Label a specific PR
gh workflow run agent_pr_labeling.yml -f pr_number=123

# Dry run (test without applying)
gh workflow run agent_pr_labeling.yml -f pr_number=123 -f dry_run=true
```

#### Using Python Script Directly

```bash
# Set environment variables
export GITHUB_TOKEN="your_github_token"
export GITHUB_REPOSITORY="synamedia-evo-sw/evo_middleware"

# Run the agent
python .github/scripts/pr_label_agent.py --pr-number 123

# Dry run mode
python .github/scripts/pr_label_agent.py --pr-number 123 --dry-run

# Specify repo and token directly
python .github/scripts/pr_label_agent.py \
  --pr-number 123 \
  --repo "owner/repo" \
  --token "github_token"
```

## Examples

### Example 1: Bug Fix in Network Component

**PR Title:** "Fix memory leak in network module"

**Changed Files:**
- `network/connection.c`
- `network/socket.c`

**Assigned Labels:** `bug`, `network`

---

### Example 2: New Feature with Documentation

**PR Title:** "Add authentication mechanism to security layer"

**Changed Files:**
- `security/auth.c`
- `security/auth.h`
- `docs/security_guide.md`

**Assigned Labels:** `feature`, `security`, `documentation`

---

### Example 3: Test-Only PR

**PR Title:** "Add unit tests for HAL component"

**Changed Files:**
- `HAL/test/test_hal.c`
- `HAL/test/test_hal_utils.c`

**Assigned Labels:** `test`, `HAL`

---

### Example 4: Critical Security Fix

**PR Title:** "Security: Fix critical vulnerability in authentication"

**PR Description:** "URGENT: Fixes CVE-2024-XXXX. High priority security patch."

**Changed Files:**
- `security/auth.c`

**Assigned Labels:** `bug`, `security`, `priority:high`

---

### Example 5: Documentation Update

**PR Title:** "Update README and installation documentation"

**Changed Files:**
- `README.md`
- `docs/installation.md`
- `docs/quickstart.md`

**Assigned Labels:** `documentation`

---

### Example 6: Already Labeled PR

**Current Labels:** `bug` (manually assigned)

**Action:** ⏭️ Skipped - PR already has labels (agent won't modify)

## Configuration

### Required Repository Labels

For best results, ensure your repository has these labels:

#### Type Labels
- `bug` - Bug fixes
- `feature` - New features
- `enhancement` - Improvements
- `documentation` - Documentation updates
- `test` - Test additions/modifications
- `refactor` - Code refactoring
- `security` - Security-related changes
- `performance` - Performance improvements

#### Component Labels
- `HAL` - Hardware Abstraction Layer
- `core` - Core functionality
- `engine` - Engine components
- `network` - Network-related
- `security` - Security module
- `player` - Player components
- `metadata` - Metadata handling
- `system` - System-level changes

#### Priority Labels
- `priority:high` - High priority
- `priority:medium` - Medium priority
- `priority:low` - Low priority

#### Status Labels
- `work-in-progress` - Work in progress
- `breaking-change` - Breaking changes

#### Other Labels
- `workflow` - GitHub Actions workflows
- `tooling` - Tooling and scripts
- `dependencies` - Dependency updates

### Creating Missing Labels

If labels don't exist, create them via:

1. **GitHub UI**: Repository → Issues → Labels → New label
2. **GitHub CLI**:
   ```bash
   gh label create "bug" --description "Bug fixes" --color "d73a4a"
   gh label create "feature" --description "New features" --color "0e8a16"
   gh label create "documentation" --description "Documentation updates" --color "0075ca"
   ```

## Troubleshooting

### Agent Skips PR

**Symptom:** Agent runs but doesn't assign labels

**Possible Causes:**
1. ✅ PR already has labels (expected behavior)
2. ✅ PR is closed or merged (expected behavior)
3. ❌ No matching labels found in repository
4. ❌ No patterns matched in PR content

**Solution:**
- Check if PR already has labels (manual or from another automation)
- Ensure repository has standard labels created
- Verify PR title/description contains recognizable keywords
- Check logs for detailed analysis output

---

### No Labels Assigned

**Symptom:** Agent runs successfully but finds no appropriate labels

**Possible Causes:**
1. PR content is ambiguous or generic
2. Changed files don't match any component patterns
3. No keywords match in title/description
4. Required labels don't exist in repository

**Solution:**
- Make PR title more descriptive with clear keywords
- Ensure repository has the standard label set
- Run in dry-run mode to see analysis output
- Add more descriptive content to PR description

---

### Permission Error

**Symptom:** "Error assigning labels: 403 Forbidden"

**Cause:** Workflow doesn't have permission to write labels

**Solution:** Verify workflow has correct permissions:
```yaml
permissions:
  contents: read
  pull-requests: write
  issues: write
```

---

### API Rate Limiting

**Symptom:** "Error fetching labels: API rate limit exceeded"

**Cause:** Too many API calls in short time

**Solution:**
- Agent caches labels to minimize API calls
- Wait for rate limit to reset (typically 1 hour)
- Use GitHub App tokens for higher rate limits

## Best Practices

### For PR Authors

✅ **DO:**
- Use descriptive PR titles with clear action words (fix, add, update)
- Include component names in title when relevant
- Mention if change is high priority or breaking
- Keep changes focused to single component when possible

❌ **DON'T:**
- Use vague titles like "Update files" or "Changes"
- Mix unrelated changes (e.g., feature + refactor + docs in one PR)
- Rely solely on auto-labeling for critical PRs (you can add labels manually)

### For Repository Maintainers

✅ **DO:**
- Maintain a consistent set of labels across the repository
- Review auto-assigned labels periodically
- Add additional labels manually when needed
- Use dry-run mode to test changes to labeling logic

❌ **DON'T:**
- Remove labels that were auto-assigned without understanding why
- Over-rely on automation (human judgment is still important)
- Create too many labels (keep it manageable)

## Advanced Usage

### Testing Label Assignment

Before deploying changes to the labeling logic:

```bash
# Test on a specific PR without applying labels
python .github/scripts/pr_label_agent.py --pr-number 123 --dry-run
```

Output will show:
- Available repository labels
- PR details and current state
- Analysis results from title, description, and files
- Labels that would be assigned
- Reasoning for each label choice

### Batch Processing

To label multiple PRs:

```bash
#!/bin/bash
# Label all unlabeled PRs

for pr in 120 121 122 123; do
  echo "Processing PR #$pr"
  python .github/scripts/pr_label_agent.py --pr-number $pr
  sleep 2  # Rate limiting
done
```

## Workflow Permissions

The workflow requires these permissions:

```yaml
permissions:
  contents: read          # Read repository contents
  pull-requests: write    # Modify PR labels
  issues: write          # Write labels (PRs are issues)
```

## Integration with Other Workflows

The PR Label Agent integrates seamlessly with:
- **PR Analysis Workflow**: Labels help categorize PRs in reports
- **PR Checks Workflow**: Can trigger different checks based on labels
- **CodeQL Workflow**: Security-labeled PRs get extra scrutiny
- **Auto-merge Workflows**: Can use labels for merge criteria

## Monitoring and Analytics

Track labeling effectiveness:

1. **Check workflow runs**: Actions → Auto Label PRs
2. **Review assigned labels**: Look for patterns in successful assignments
3. **Identify gaps**: PRs that weren't labeled might need better patterns
4. **Adjust logic**: Update keywords or file patterns based on usage

## Support and Feedback

If you encounter issues or have suggestions:

1. Check the workflow run logs for detailed output
2. Test with dry-run mode to understand the analysis
3. Review the agent configuration in `.github/agents/pr-label-agent.md`
4. Report issues with examples of PRs that weren't labeled correctly

## Version Information

**Agent Version:** 1.0  
**Created:** November 2025  
**Script:** `.github/scripts/pr_label_agent.py`  
**Workflow:** `.github/workflows/agent_pr_labeling.yml`  
**Documentation:** `.github/agents/pr-label-agent.md`
