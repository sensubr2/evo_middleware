#!/usr/bin/env python3
"""
Delete specific wiki pages by date.
This script deletes wiki pages for specific dates.

Usage:
    python3 delete_specific_wiki_pages.py <wiki_dir> <date1> [date2] [date3] ...

Example:
    # Delete pages for Jan 18 and Jan 19, 2026
    python3 delete_specific_wiki_pages.py /path/to/wiki 2026-01-18 2026-01-19
    
    # Dry run (preview only)
    python3 delete_specific_wiki_pages.py /path/to/wiki 2026-01-18 2026-01-19 --dry-run

Note: This script should be run inside a cloned wiki repository.
      After running, commit and push the changes.
"""

import os
import re
import sys
import argparse
from pathlib import Path


def delete_wiki_page(wiki_dir, date, dry_run=False):
    """
    Delete a wiki page for a specific date.
    
    Args:
        wiki_dir: Path to the wiki repository
        date: Date in YYYY-MM-DD format
        dry_run: If True, only report what would be deleted
    
    Returns:
        True if page was deleted (or would be deleted), False otherwise
    """
    wiki_path = Path(wiki_dir)
    if not wiki_path.exists():
        print(f"Error: Wiki directory not found: {wiki_dir}")
        return False
    
    # Find the markdown file for this date
    page_file = wiki_path / f"evo_mw-matrics-L3-{date}.md"
    
    if not page_file.exists():
        print(f"  ⚠️  Page not found: {page_file.name}")
        return False
    
    if dry_run:
        print(f"  🗑️  Would delete: {page_file.name}")
    else:
        try:
            page_file.unlink()
            print(f"  ✅ Deleted: {page_file.name}")
        except Exception as e:
            print(f"  ❌ Error deleting {page_file.name}: {e}")
            return False
    
    # Also delete associated image directory
    image_dir = wiki_path / 'images' / 'l3-metrics' / date
    if image_dir.exists():
        if dry_run:
            print(f"  🗑️  Would delete directory: {image_dir}")
        else:
            try:
                import shutil
                shutil.rmtree(image_dir)
                print(f"  ✅ Deleted directory: {image_dir}")
            except Exception as e:
                print(f"  ⚠️  Error deleting directory {image_dir}: {e}")
    
    return True


def update_main_page_links(wiki_dir, deleted_dates, dry_run=False):
    """
    Remove deleted page links from the main wiki page.
    
    Args:
        wiki_dir: Path to the wiki repository
        deleted_dates: List of dates that were deleted
        dry_run: If True, only report what would be changed
    """
    wiki_path = Path(wiki_dir)
    main_page = wiki_path / 'evo_mw-matrics-L3.md'
    
    if not main_page.exists():
        print(f"\n  ⚠️  Main wiki page not found: {main_page}")
        return
    
    with open(main_page, 'r') as f:
        content = f.read()
    
    original_content = content
    removed_count = 0
    
    # Remove sections for each deleted date
    for date in deleted_dates:
        page_name = f"evo_mw-matrics-L3-{date}"
        # Pattern to match date links in the wiki page
        # ### [2026-01-19](evo_mw-matrics-L3-2026-01-19) - Run #12345
        pattern = f'### \\[{re.escape(date)}\\]\\({re.escape(page_name)}\\) - Run #\\d+.*?(?=---\\n\\n|### \\[|$)'
        
        match = re.search(pattern, content, flags=re.DOTALL)
        if match:
            content = re.sub(pattern, '', content, flags=re.DOTALL)
            removed_count += 1
            print(f"  🗑️  Removing link to: {date}")
    
    if removed_count > 0:
        if dry_run:
            print(f"\n  Would remove {removed_count} link(s) from main page")
        else:
            with open(main_page, 'w') as f:
                f.write(content)
            print(f"\n  ✅ Removed {removed_count} link(s) from main page")
    else:
        print(f"\n  ✓  No links to remove from main page")


def main():
    parser = argparse.ArgumentParser(
        description='Delete specific wiki pages by date',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Delete pages for Jan 18 and Jan 19, 2026
  %(prog)s /path/to/wiki 2026-01-18 2026-01-19
  
  # Dry run to see what would be deleted
  %(prog)s /path/to/wiki 2026-01-18 2026-01-19 --dry-run
        """
    )
    
    parser.add_argument('wiki_dir', help='Path to the wiki repository')
    parser.add_argument('dates', nargs='+', help='Dates in YYYY-MM-DD format')
    parser.add_argument('--dry-run', action='store_true',
                        help='Show what would be deleted without actually deleting')
    
    args = parser.parse_args()
    
    # Filter out --dry-run from dates if it was passed as positional arg
    dates = [d for d in args.dates if d != '--dry-run']
    
    # Validate date format
    valid_dates = []
    for date in dates:
        if not re.match(r'^\d{4}-\d{2}-\d{2}$', date):
            print(f"⚠️  Invalid date format: {date} (expected YYYY-MM-DD)")
        else:
            valid_dates.append(date)
    
    if not valid_dates:
        print("Error: No valid dates provided")
        sys.exit(1)
    
    print("=" * 70)
    print("Delete Specific Wiki Pages")
    print("=" * 70)
    print(f"Wiki directory: {args.wiki_dir}")
    print(f"Dates to delete: {', '.join(valid_dates)}")
    print(f"Mode: {'DRY RUN' if args.dry_run else 'DELETE'}")
    print()
    
    # Delete pages
    deleted_dates = []
    for date in valid_dates:
        print(f"Processing: {date}")
        if delete_wiki_page(args.wiki_dir, date, args.dry_run):
            deleted_dates.append(date)
        print()
    
    # Update main page
    if deleted_dates:
        print("Updating main wiki page...")
        update_main_page_links(args.wiki_dir, deleted_dates, args.dry_run)
    
    print()
    print("=" * 70)
    print("Summary:")
    print(f"  Pages {'that would be' if args.dry_run else ''} deleted: {len(deleted_dates)}")
    
    if args.dry_run:
        print()
        print("This was a dry run. No files were actually deleted.")
        print("Run without --dry-run to perform the deletion.")
    else:
        print()
        print("Deletion completed!")
        print("Next steps:")
        print("  1. Review the changes: git status")
        print("  2. Commit the changes: git add . && git commit -m 'Delete wiki pages for specific dates'")
        print("  3. Push to wiki: git push")
    
    print("=" * 70)


if __name__ == '__main__':
    main()
