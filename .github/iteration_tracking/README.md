# Iteration Tracking Data Structure

This directory stores iteration tracking data and reports.

## Files

- `tracking_data.json` - Historical snapshots and iteration data
- `summary.md` - Overall summary across all iterations
- `iteration_report_*.md` - Individual iteration reports

## Data Structure

### tracking_data.json

```json
{
  "snapshots": [
    {
      "project_title": "Project Name",
      "items": [
        {
          "number": 123,
          "title": "Issue title",
          "state": "OPEN|CLOSED",
          "created_at": "2025-11-01T10:00:00Z",
          "closed_at": "2025-11-15T10:00:00Z",
          "url": "https://github.com/...",
          "repository": "org/repo",
          "labels": ["bug", "feature"],
          "project_fields": {
            "Status": "In Progress",
            "Iteration": {
              "title": "Sprint 1",
              "startDate": "2025-11-01",
              "duration": 14
            }
          },
          "prs": [
            {
              "number": 456,
              "title": "PR title",
              "state": "open",
              "merged": false
            }
          ]
        }
      ],
      "snapshot_time": "2025-11-20T10:00:00Z"
    }
  ],
  "iterations": {
    "Sprint 1": {
      "start_date": "2025-11-01",
      "duration": 14,
      "issues": {
        "org/repo#123": [
          {
            "timestamp": "2025-11-20T10:00:00Z",
            "state": "OPEN",
            "status": "In Progress",
            "pr_count": 1
          }
        ]
      }
    }
  }
}
```

## Reports

Reports are generated in Markdown format with:
- Summary statistics
- Issue status breakdown
- Completion graphs (ASCII art)
- PR distribution charts

See `README_ITERATION_TRACKING.md` for more information.
