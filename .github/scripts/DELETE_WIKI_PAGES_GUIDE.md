# How to Delete Specific Wiki Pages

This guide shows how to delete specific wiki pages (e.g., for dates 2026-01-18 and 2026-01-19).

## Quick Steps

```bash
# 1. Clone the wiki repository
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git wiki_repo
cd wiki_repo

# 2. Delete specific pages (dry-run first to preview)
python3 ../.github/scripts/delete_specific_wiki_pages.py . 2026-01-18 2026-01-19 --dry-run

# 3. If the preview looks good, run actual deletion
python3 ../.github/scripts/delete_specific_wiki_pages.py . 2026-01-18 2026-01-19

# 4. Commit and push the changes
git add .
git commit -m "Delete wiki pages for 2026-01-18 and 2026-01-19"
git push
```

## What the Script Does

1. **Deletes the markdown page** for each date (e.g., `evo_mw-matrics-L3-2026-01-19.md`)
2. **Removes image directories** for each date (e.g., `images/l3-metrics/2026-01-19/`)
3. **Updates main page** (`evo_mw-matrics-L3.md`) to remove links to deleted pages

## Script Location

`.github/scripts/delete_specific_wiki_pages.py`

## Usage Examples

### Delete pages for Jan 18 and Jan 19:
```bash
python3 delete_specific_wiki_pages.py /path/to/wiki 2026-01-18 2026-01-19
```

### Preview what would be deleted (safe):
```bash
python3 delete_specific_wiki_pages.py /path/to/wiki 2026-01-18 2026-01-19 --dry-run
```

### Delete a single page:
```bash
python3 delete_specific_wiki_pages.py /path/to/wiki 2026-01-19
```

### Delete multiple pages:
```bash
python3 delete_specific_wiki_pages.py /path/to/wiki 2026-01-15 2026-01-16 2026-01-17 2026-01-18 2026-01-19
```

## Alternative: Use cleanup_wiki_pages.py

If you want to clean up all pages older than a certain date:

```bash
# Keep only pages from the last 7 days (deletes older ones)
python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 7

# Preview first
python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 7 --dry-run
```

## Important Notes

- **Always run with `--dry-run` first** to preview what will be deleted
- The script requires the wiki repository to be cloned locally
- After deletion, you must commit and push changes
- The main page (`evo_mw-matrics-L3.md`) is automatically updated to remove dead links

## Troubleshooting

### "Wiki directory not found"
- Ensure you've cloned the wiki repository first
- Check that you're in the correct directory

### "Page not found"
- The page may already be deleted
- Check the date format (must be YYYY-MM-DD)
- Verify the page exists by checking the wiki online

### Permission denied when pushing
- Ensure you have write access to the wiki
- Check that you're authenticated with GitHub
