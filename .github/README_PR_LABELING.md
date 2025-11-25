# PR Label Agent - Technical Documentation

## Architecture Overview

The PR Label Agent consists of three main components:

1. **Agent Configuration** (`.github/agents/pr-label-agent.md`)
   - Defines the agent's purpose and expertise
   - Documents labeling rules and strategies
   - Provides guidelines for label assignment

2. **Python Script** (`.github/scripts/pr_label_agent.py`)
   - Implements the labeling logic
   - Interfaces with GitHub API
   - Performs content analysis

3. **GitHub Workflow** (integrated into `.github/workflows/pull_request_workflow.yml`)
   - Automates execution on PR events
   - Runs as part of the main PR workflow
   - Manages permissions and environment

## Component Details

### Python Script: pr_label_agent.py

#### Class: PRLabelAgent

**Purpose:** Main class that encapsulates all PR labeling logic

**Initialization:**
```python
agent = PRLabelAgent(repo_owner, repo_name, github_token)
```

**Key Methods:**

##### 1. `fetch_available_labels() -> Dict[str, Dict]`
Fetches all labels from the repository and caches them.

**Returns:** Dictionary mapping lowercase label names to label details:
```python
{
    "bug": {
        "name": "bug",
        "color": "d73a4a",
        "description": "Bug fixes"
    },
    ...
}
```

**API Calls:** `GET /repos/{owner}/{repo}/labels` (paginated)

##### 2. `get_pr_details(pr_number: int) -> Dict`
Retrieves PR information including title, description, state, and current labels.

**API Calls:** `GET /repos/{owner}/{repo}/pulls/{pr_number}`

##### 3. `get_pr_files(pr_number: int) -> List[Dict]`
Fetches list of files changed in the PR.

**Returns:** List of file objects with filename, status, additions, deletions

**API Calls:** `GET /repos/{owner}/{repo}/pulls/{pr_number}/files` (paginated)

##### 4. `analyze_title(title: str) -> Set[str]`
Extracts potential labels from PR title using keyword matching.

**Analysis:**
- Converts title to lowercase
- Matches against predefined keyword lists
- Returns set of detected label keys

**Keyword Categories:**
- Type keywords (bug, feature, enhancement, etc.)
- Priority keywords (urgent, critical, etc.)
- Status keywords (WIP, draft, etc.)

##### 5. `analyze_description(description: str) -> Set[str]`
Analyzes PR description for label indicators.

**Detects:**
- Breaking changes ("BREAKING CHANGE")
- Priority indicators (urgent, critical)
- Security mentions (security, vulnerability, CVE)

##### 6. `analyze_files(files: List[Dict]) -> Set[str]`
Analyzes changed files to determine component and type labels.

**Logic:**
- File path pattern matching
- Component directory counting
- Type detection (docs, tests, workflows)
- Threshold-based assignment (≥30% threshold for components)

**Returns:** Set of label keys detected from files

##### 7. `determine_labels(pr_data: Dict, files: List[Dict]) -> List[str]`
Combines all analysis results to determine final labels.

**Process:**
1. Collect labels from title analysis
2. Collect labels from description analysis
3. Collect labels from file analysis
4. Add draft label if applicable
5. Resolve to actual label names
6. Limit to max 5 labels

##### 8. `assign_labels(pr_number: int, labels: List[str], dry_run: bool) -> bool`
Assigns labels to the PR via GitHub API.

**Parameters:**
- `pr_number`: PR to label
- `labels`: List of label names to assign
- `dry_run`: If True, only logs without applying

**API Calls:** `POST /repos/{owner}/{repo}/issues/{pr_number}/labels`

##### 9. `should_label_pr(pr_data: Dict) -> bool`
Determines if a PR should be labeled.

**Criteria:**
- PR must be in "open" state
- PR must have no existing labels

**Returns:** True if PR should be labeled, False otherwise

##### 10. `process_pr(pr_number: int, dry_run: bool) -> bool`
Main entry point that orchestrates the entire labeling process.

**Workflow:**
1. Fetch available labels
2. Get PR details
3. Check if PR should be labeled
4. Get changed files
5. Determine appropriate labels
6. Assign labels (if not dry run)

### GitHub Workflow: pull_request_workflow.yml (auto_label job)

#### Triggers

**Automatic Triggers:**
```yaml
pull_request:
  types: [opened, synchronize, ready_for_review, reopened]
```

The `auto_label` job within this workflow runs only on:
- opened
- reopened  
- ready_for_review

**Manual Trigger:**
No longer available. PR labeling now runs automatically as part of the main PR workflow.

**Note:** For manual labeling, you can re-run the workflow or use the Python script directly.

#### Jobs

**Job: auto_label**

**Steps:**
1. Checkout repository
2. Setup Python 3.11
3. Install dependencies (requests)
4. Run PR label agent (auto or manual mode)
5. Display summary

**Permissions Required:**
- `contents: read` - Access repository files
- `pull-requests: write` - Modify PR labels
- `issues: write` - Write labels (PRs are issues in GitHub API)

## Label Assignment Logic

### Priority System

Labels are assigned based on this priority hierarchy:

1. **High Priority** (assign immediately):
   - Direct keyword match in title
   - ≥70% of files in single component
   - Explicit priority keywords

2. **Medium Priority** (assign with confidence):
   - Keyword in description
   - ≥30% of files in component
   - File type patterns match

3. **Low Priority** (skip):
   - Ambiguous changes
   - No clear patterns
   - Mixed/scattered changes

### Multi-Label Strategy

The agent can assign multiple labels from different categories:

1. **Type Label (0-1)**: Primary change type
   - Priority: bug > feature > enhancement > documentation > test > refactor

2. **Component Labels (0-3)**: Affected components
   - Assigned when ≥30% of files in component directory
   - Max 3 component labels to avoid over-labeling

3. **Priority Label (0-1)**: Urgency indicator
   - Only assigned if explicitly mentioned
   - Keywords: urgent, critical, high priority, blocker

4. **Status Label (0-1)**: PR state
   - work-in-progress for drafts
   - breaking-change if mentioned in description

5. **Special Labels (0-2)**: File type indicators
   - documentation, test, workflow, tooling

**Maximum:** 5 total labels per PR

### Threshold Values

```python
COMPONENT_THRESHOLD = 0.3  # 30% of files must be in component
MAX_LABELS = 5             # Maximum labels to assign
```

## API Usage and Rate Limiting

### API Calls Per PR

Typical API calls for one PR:

1. `GET /repos/{owner}/{repo}/labels` (1 call, paginated, cached)
2. `GET /repos/{owner}/{repo}/pulls/{pr_number}` (1 call)
3. `GET /repos/{owner}/{repo}/pulls/{pr_number}/files` (1 call, paginated)
4. `POST /repos/{owner}/{repo}/issues/{pr_number}/labels` (1 call, conditional)

**Total:** 4 API calls per PR (3 if labels not assigned)

### Caching Strategy

**Label Cache:**
- Labels fetched once per agent run
- Stored in `self.available_labels`
- Reduces API calls for bulk operations

**Rate Limit Handling:**
- Uses timeout on all requests (30 seconds)
- Implements proper error handling
- No automatic retry (fail fast)

### Authentication

Uses GitHub token from environment:
- `GITHUB_TOKEN` secret in workflows (automatic)
- `--token` CLI argument (manual)

**Required Scopes:**
- `repo` - Full repository access
- `write:org` - For organization repositories (if applicable)

## Error Handling

### Error Categories

1. **API Errors (RequestException)**
   - Network timeouts
   - Rate limiting
   - Permission errors
   - Not found errors

2. **Data Errors**
   - Missing required fields
   - Invalid JSON responses
   - Empty label lists

3. **Logic Errors**
   - No labels available
   - No patterns matched
   - PR already labeled

### Error Responses

**Graceful Degradation:**
- Errors don't fail the workflow
- Clear error messages logged
- Exit code 1 for failures, 0 for success

**Example Error Output:**
```
❌ Error fetching PR details: 404 Not Found
⚠️  Error fetching files: API rate limit exceeded
⏭️  Skipping: PR already has 2 label(s)
```

## Testing

### Unit Testing Strategy

**Test Cases:**

1. **Label Fetching**
   - Test empty repository
   - Test paginated results
   - Test API errors

2. **Title Analysis**
   - Test each keyword category
   - Test multiple keyword matches
   - Test case insensitivity

3. **Description Analysis**
   - Test breaking change detection
   - Test priority keywords
   - Test empty descriptions

4. **File Analysis**
   - Test component detection
   - Test threshold logic
   - Test special file types
   - Test mixed components

5. **Label Assignment**
   - Test max labels limit
   - Test duplicate handling
   - Test priority ordering

### Integration Testing

**Test Scenarios:**

1. **New Bug Fix PR**
   ```
   Title: "Fix memory leak in network"
   Files: ["network/connection.c"]
   Expected: ["bug", "network"]
   ```

2. **Feature PR with Tests**
   ```
   Title: "Add new feature"
   Files: ["core/feature.c", "core/test/test_feature.c"]
   Expected: ["feature", "core", "test"]
   ```

3. **Documentation Only**
   ```
   Title: "Update docs"
   Files: ["README.md", "docs/guide.md"]
   Expected: ["documentation"]
   ```

4. **Already Labeled**
   ```
   Current Labels: ["bug"]
   Expected: Skip (no changes)
   ```

### Manual Testing

**Test Procedure:**

1. Create test PR with known characteristics
2. Run agent in dry-run mode:
   ```bash
   python .github/scripts/pr_label_agent.py --pr-number TEST_PR --dry-run
   ```
3. Verify detected labels match expectations
4. Run without dry-run to actually apply labels
5. Verify labels appear on PR
6. Verify workflow summary shows correct information

## Performance Considerations

### Execution Time

**Typical Run Time:**
- Label fetch: 0.5-1s (cached after first run)
- PR details fetch: 0.5s
- Files fetch: 0.5-2s (depends on file count)
- Analysis: <0.1s
- Label assignment: 0.5s

**Total:** 2-4 seconds per PR

### Optimization Opportunities

1. **Parallel Processing**
   - Fetch PR details and files concurrently
   - Analyze title/description while fetching files

2. **Caching**
   - Cache labels across multiple PRs (in workflow runs)
   - Cache file analysis results

3. **Batch Operations**
   - Process multiple PRs in single workflow run
   - Use GraphQL API for reduced round trips

## Security Considerations

### Token Security

**Best Practices:**
- Never log GitHub tokens
- Use secrets for token storage
- Limit token scope to minimum required
- Use short-lived tokens when possible

### Input Validation

**Validated Inputs:**
- PR number must be integer
- Repository format must be "owner/name"
- Label names sanitized before assignment

### API Safety

**Protections:**
- Timeout on all requests (30s)
- Error handling for all API calls
- No shell command injection
- No file system access outside scripts

## Maintenance

### Updating Keyword Lists

To add new keywords for label detection:

1. Edit `pr_label_agent.py`
2. Find the keyword dictionaries in `analyze_title()` or `analyze_description()`
3. Add keywords to appropriate category
4. Test with dry-run mode
5. Deploy changes

**Example:**
```python
type_keywords = {
    "bug": ["fix", "bug", "issue", "error", "crash", "defect", "hotfix"],  # Added hotfix
    ...
}
```

### Adding New Component Labels

To support new component directories:

1. Create label in repository
2. Edit `component_map` in `analyze_files()`
3. Add directory pattern
4. Test with PRs affecting that component

**Example:**
```python
component_map = {
    "HAL": ["HAL/"],
    "new_component": ["new_component/"],  # Added
    ...
}
```

### Adjusting Thresholds

To change when component labels are assigned:

```python
# In analyze_files() method
if count / total_files >= 0.3:  # Change this threshold
    detected_labels.add(component.lower())
```

Lower threshold = more labels assigned (less strict)
Higher threshold = fewer labels assigned (more strict)

## Future Enhancements

### Potential Improvements

1. **Machine Learning**
   - Train model on historical PRs
   - Learn label patterns from repository
   - Improve accuracy over time

2. **Advanced Analysis**
   - Code diff analysis (not just file names)
   - Semantic analysis of PR content
   - Issue reference parsing

3. **Configuration File**
   - YAML config for keyword lists
   - Repository-specific rules
   - Custom threshold values

4. **Label Suggestions**
   - Comment on PR with suggested labels
   - Request maintainer confirmation
   - Learn from accepted/rejected suggestions

5. **Integration**
   - Slack/Discord notifications
   - JIRA issue linking
   - Automated PR routing

## Troubleshooting Guide

### Common Issues

#### Issue: "No labels found in repository"

**Cause:** Repository has no labels created

**Solution:**
1. Create standard label set using GitHub UI or CLI
2. Refer to QUICKSTART_PR_LABELING.md for recommended labels

#### Issue: "API rate limit exceeded"

**Cause:** Too many API requests in short time

**Solution:**
1. Wait for rate limit reset (check headers)
2. Implement exponential backoff (future enhancement)
3. Use caching more aggressively

#### Issue: "Permission denied"

**Cause:** Token lacks required permissions

**Solution:**
1. Verify workflow permissions:
   ```yaml
   permissions:
     pull-requests: write
     issues: write
   ```
2. Check token scopes (needs `repo` access)

#### Issue: "Labels not assigned but no error"

**Cause:** PR doesn't meet criteria for labeling

**Solution:**
1. Check if PR already has labels
2. Verify PR is in "open" state
3. Run with `--dry-run` to see analysis
4. Review logs for skip messages

## References

### GitHub API Documentation
- [Labels API](https://docs.github.com/en/rest/issues/labels)
- [Pull Requests API](https://docs.github.com/en/rest/pulls/pulls)
- [Issues API](https://docs.github.com/en/rest/issues/issues)

### Related Documentation
- [QUICKSTART_PR_LABELING.md](QUICKSTART_PR_LABELING.md) - User guide
- [pr-label-agent.md](agents/pr-label-agent.md) - Agent configuration
- [Pull Request Workflow](workflows/pull_request_workflow.yml) - Main PR workflow (includes auto_label job)

## Version History

**v1.1** (November 2025)
- Integrated into main pull_request_workflow.yml
- Optimized to prevent duplicate workflow runs
- Removed standalone workflow file

**v1.0** (November 2025)
- Initial implementation
- Basic keyword matching
- File pattern analysis
- Multi-label support
- Dry-run mode
- Comprehensive documentation

---

**Maintained by:** Synamedia EVO Software Team  
**Last Updated:** November 2025
