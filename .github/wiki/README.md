# GitHub Wiki Content for evo_middleware

This directory contains markdown files that should be added to the GitHub Wiki at:
https://github.com/synamedia-evo-sw/evo_middleware/wiki

## How to Update the Wiki

GitHub wikis are stored in a separate Git repository. To update the wiki:

### Option 1: Via GitHub Web UI (Recommended)
1. Go to the [Wiki page](https://github.com/synamedia-evo-sw/evo_middleware/wiki)
2. Click "New Page" or edit an existing page
3. Copy the content from the corresponding `.md` file in this directory
4. Save the page

### Option 2: Via Git Clone
```bash
# Clone the wiki repository
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git

# Copy the wiki pages
cp .github/wiki/CodeQL-Report.md evo_middleware.wiki/CodeQL-Report.md
cp .github/wiki/evo_mw-matrics-L3.md evo_middleware.wiki/evo_mw-matrics-L3.md

# Commit and push
cd evo_middleware.wiki
git add .
git commit -m "Add wiki documentation"
git push
```

## Available Wiki Pages

### CodeQL Report
- **File:** `CodeQL-Report.md`
- **Wiki URL:** https://github.com/synamedia-evo-sw/evo_middleware/wiki/CodeQL-Report
- **Description:** Complete documentation for CodeQL security analysis reports, triggers, and access methods

### evo_mw L3 Metrics
- **File:** `evo_mw-matrics-L3.md`
- **Wiki URL:** https://github.com/synamedia-evo-sw/evo_middleware/wiki/evo_mw-matrics-L3
- **Description:** Comprehensive L3 testing metrics and visualizations including:
  - Daily test reports and failure analysis
  - Sanity Test Matrix (line graph visualization)
  - Test failure ranking and categorization
  - Project and target-level trends
  - Historical data access and troubleshooting

## How to Add to GitHub Wiki

Since GitHub wikis are stored in a separate Git repository, the wiki page content has been prepared in `.github/wiki/CodeQL-Report.md`. To add it to the actual GitHub wiki:

### Option 1: Manual Creation (Recommended)
1. Go to https://github.com/synamedia-evo-sw/evo_middleware/wiki
2. Click **"New Page"** or **"Create the first page"**
3. Set the page title to: `CodeQL-Report`
4. Copy the contents from `.github/wiki/CodeQL-Report.md`
5. Paste into the wiki editor
6. Click **"Save Page"**

### Option 2: Via Git (if you have wiki access)
```bash
# Clone wiki repository
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git

# Copy the wiki page
cp .github/wiki/CodeQL-Report.md evo_middleware.wiki/

# Commit and push
cd evo_middleware.wiki
git add CodeQL-Report.md
git commit -m "Add CodeQL Security Analysis Reports wiki page"
git push
```

## Wiki Page Structure

The wiki page includes:

1. **Overview** - Introduction to CodeQL analysis workflow
2. **Schedule & Triggers** - Details on automated and manual triggers
3. **Report Formats** - Three formats: Console, Markdown, and Step Summary
4. **Alert Severity Levels** - Icon legend and descriptions
5. **Components Analyzed** - List of middleware components
6. **Workflow Behavior** - How and when the analysis runs
7. **Report Retention** - Where reports are stored and for how long
8. **Accessing Historical Reports** - How to find past reports
9. **Troubleshooting** - Common issues and solutions
10. **Quick Reference** - Commands for triggering and viewing reports

The wiki page is ready to be uploaded to the GitHub wiki at:
`https://github.com/synamedia-evo-sw/evo_middleware/wiki/CodeQL-Report`

Let me now create a README file in the wiki directory with instructions:

<function_calls>
<invoke name="create">
<parameter name="file_text"># GitHub Wiki Content for CodeQL Reports

This directory contains markdown files intended for the GitHub Wiki.

## How to Add to GitHub Wiki

Since GitHub wikis are stored in a separate Git repository, these files need to be manually added to the wiki:

### Method 1: Via GitHub Web UI

1. Navigate to the [Wiki](https://github.com/synamedia-evo-sw/evo_middleware/wiki) page
2. Click "New Page" or edit existing "CodeQL-Report" page
3. Copy content from `.github/wiki/CodeQL-Report.md`
4. Paste into the wiki editor
5. Save the page

### Method 2: Via Git (if wiki is initialized)

```bash
# Clone wiki repository
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git

# Copy the wiki page
cp .github/wiki/CodeQL-Report.md evo_middleware.wiki/

# Commit and push
cd evo_middleware.wiki
git add CodeQL-Report.md
git commit -m "Add CodeQL Security Analysis Reports documentation"
git push
```

## Files in This Directory

- **CodeQL-Report.md** - Complete documentation for CodeQL security analysis workflow, reports, and triggers

## Adding to GitHub Wiki

To add this content to the GitHub Wiki:

1. Go to the [Wiki tab](https://github.com/synamedia-evo-sw/evo_middleware/wiki) on GitHub
2. Click **"Create the first page"** (if wiki doesn't exist) or **"New Page"**
3. Set page title to: **CodeQL Report**
4. Copy the contents of `CodeQL-Report.md` into the page
5. Click **"Save Page"**

Alternatively, you can clone the wiki repository and push the content:
```bash
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git
cd evo_middleware.wiki
cp /path/to/CodeQL-Report.md ./CodeQL-Report.md
git add CodeQL-Report.md
git commit -m "Add CodeQL Report documentation"
git push
```

The wiki page will then be accessible at: https://github.com/synamedia-evo-sw/evo_middleware/wiki/CodeQL-Report
