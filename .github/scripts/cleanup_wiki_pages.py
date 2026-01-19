#!/usr/bin/env python3
"""
Cleanup script for wiki pages with date-based child pages.
This script helps clean up old daily metric pages from the wiki.

Usage:
    python3 cleanup_wiki_pages.py <wiki_dir> [--keep-days N]

Example:
    # Keep only the last 30 days of reports
    python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 30
    
    # Remove all dated child pages (keep main page)
    python3 cleanup_wiki_pages.py /path/to/wiki --keep-days 0

Note: This script should be run inside a cloned wiki repository.
"""

import os
import re
import sys
import argparse
from datetime import datetime, timedelta
from pathlib import Path


def parse_date_from_filename(filename):
    """
    Extract date from filename like 'evo_mw-matrics-L3-2026-01-19.md'
    Returns datetime object or None if no date found.
    """
    # Pattern: evo_mw-matrics-L3-YYYY-MM-DD.md
    match = re.search(r'evo_mw-matrics-L3-(\d{4})-(\d{2})-(\d{2})\.md', filename)
    if match:
        year, month, day = match.groups()
        try:
            return datetime(int(year), int(month), int(day))
        except ValueError:
            return None
    return None


def cleanup_old_wiki_pages(wiki_dir, keep_days=30, dry_run=False):
    """
    Clean up old wiki pages, keeping only recent ones.
    
    Args:
        wiki_dir: Path to the wiki repository
        keep_days: Number of days to keep (0 = delete all dated pages)
        dry_run: If True, only report what would be deleted
    
    Returns:
        Tuple of (deleted_count, kept_count)
    """
    wiki_path = Path(wiki_dir)
    if not wiki_path.exists():
        print(f"Error: Wiki directory not found: {wiki_dir}")
        return 0, 0
    
    # Calculate cutoff date
    cutoff_date = datetime.now() - timedelta(days=keep_days)
    print(f"Cutoff date: {cutoff_date.strftime('%Y-%m-%d')}")
    print(f"Mode: {'DRY RUN' if dry_run else 'DELETE'}")
    print()
    
    deleted_count = 0
    kept_count = 0
    
    # Find all dated wiki pages
    for md_file in wiki_path.glob('evo_mw-matrics-L3-*.md'):
        file_date = parse_date_from_filename(md_file.name)
        
        if file_date is None:
            print(f"  ⚠️  Skipping (no date found): {md_file.name}")
            continue
        
        if file_date < cutoff_date:
            # Old page - delete it
            if dry_run:
                print(f"  🗑️  Would delete: {md_file.name} ({file_date.strftime('%Y-%m-%d')})")
            else:
                try:
                    md_file.unlink()
                    print(f"  ✅ Deleted: {md_file.name} ({file_date.strftime('%Y-%m-%d')})")
                except Exception as e:
                    print(f"  ❌ Error deleting {md_file.name}: {e}")
                    continue
            deleted_count += 1
        else:
            # Recent page - keep it
            print(f"  ✓  Keeping: {md_file.name} ({file_date.strftime('%Y-%m-%d')})")
            kept_count += 1
    
    # Clean up old image directories
    images_dir = wiki_path / 'images' / 'l3-metrics'
    if images_dir.exists():
        print()
        print("Cleaning up old image directories...")
        
        for date_dir in images_dir.iterdir():
            if not date_dir.is_dir():
                continue
            
            # Skip 'latest' directory
            if date_dir.name == 'latest':
                continue
            
            # Try to parse date from directory name (YYYY-MM-DD format)
            try:
                dir_date = datetime.strptime(date_dir.name, '%Y-%m-%d')
                
                if dir_date < cutoff_date:
                    if dry_run:
                        print(f"  🗑️  Would delete directory: {date_dir.name}")
                    else:
                        try:
                            # Remove directory and all contents
                            import shutil
                            shutil.rmtree(date_dir)
                            print(f"  ✅ Deleted directory: {date_dir.name}")
                        except Exception as e:
                            print(f"  ❌ Error deleting directory {date_dir.name}: {e}")
                else:
                    print(f"  ✓  Keeping directory: {date_dir.name}")
            except ValueError:
                print(f"  ⚠️  Skipping directory (invalid date format): {date_dir.name}")
    
    return deleted_count, kept_count


def update_main_page_links(wiki_dir, dry_run=False):
    """
    Remove deleted page links from the main wiki page.
    
    Args:
        wiki_dir: Path to the wiki repository
        dry_run: If True, only report what would be changed
    """
    wiki_path = Path(wiki_dir)
    main_page = wiki_path / 'evo_mw-matrics-L3.md'
    
    if not main_page.exists():
        print(f"Main wiki page not found: {main_page}")
        return
    
    print()
    print("Updating main wiki page to remove deleted links...")
    
    with open(main_page, 'r') as f:
        content = f.read()
    
    # Get list of existing dated pages
    existing_pages = set()
    for md_file in wiki_path.glob('evo_mw-matrics-L3-*.md'):
        # Get page name without extension
        page_name = md_file.stem
        existing_pages.add(page_name)
    
    # Pattern to match date links in the wiki page
    # ### [2026-01-19](evo_mw-matrics-L3-2026-01-19) - Run #12345
    link_pattern = r'### \[(\d{4}-\d{2}-\d{2})\]\((evo_mw-matrics-L3-\d{4}-\d{2}-\d{2})\) - Run #\d+.*?(?=---\n\n|### \[|$)'
    
    removed_count = 0
    
    def check_and_remove_link(match):
        nonlocal removed_count
        date = match.group(1)
        page_name = match.group(2)
        
        if page_name not in existing_pages:
            removed_count += 1
            print(f"  🗑️  Removing link to deleted page: {date}")
            return ''  # Remove the entire section
        else:
            return match.group(0)  # Keep the section
    
    new_content = re.sub(link_pattern, check_and_remove_link, content, flags=re.DOTALL)
    
    if removed_count > 0:
        if dry_run:
            print(f"  Would remove {removed_count} links from main page")
        else:
            with open(main_page, 'w') as f:
                f.write(new_content)
            print(f"  ✅ Removed {removed_count} links from main page")
    else:
        print(f"  ✓  No links need to be removed from main page")


def main():
    parser = argparse.ArgumentParser(
        description='Clean up old wiki pages with date-based names',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Keep only the last 30 days of reports
  %(prog)s /path/to/wiki --keep-days 30
  
  # Remove all dated child pages (keep main page)
  %(prog)s /path/to/wiki --keep-days 0
  
  # Dry run to see what would be deleted
  %(prog)s /path/to/wiki --keep-days 30 --dry-run
        """
    )
    
    parser.add_argument('wiki_dir', help='Path to the wiki repository')
    parser.add_argument('--keep-days', type=int, default=30,
                        help='Number of days to keep (default: 30, 0 = delete all)')
    parser.add_argument('--dry-run', action='store_true',
                        help='Show what would be deleted without actually deleting')
    
    args = parser.parse_args()
    
    print("=" * 70)
    print("Wiki Page Cleanup Script")
    print("=" * 70)
    print(f"Wiki directory: {args.wiki_dir}")
    print(f"Keep days: {args.keep_days}")
    print()
    
    # Clean up old pages
    deleted, kept = cleanup_old_wiki_pages(args.wiki_dir, args.keep_days, args.dry_run)
    
    # Update main page to remove links to deleted pages
    if not args.dry_run and deleted > 0:
        update_main_page_links(args.wiki_dir, args.dry_run)
    
    print()
    print("=" * 70)
    print("Summary:")
    print(f"  Pages {'that would be' if args.dry_run else ''} deleted: {deleted}")
    print(f"  Pages kept: {kept}")
    
    if args.dry_run:
        print()
        print("This was a dry run. No files were actually deleted.")
        print("Run without --dry-run to perform the cleanup.")
    else:
        print()
        print("Cleanup completed!")
        print("Remember to commit and push the changes to the wiki repository:")
        print("  cd <wiki_dir>")
        print("  git add .")
        print("  git commit -m 'Clean up old L3 metrics pages'")
        print("  git push")
    
    print("=" * 70)


if __name__ == '__main__':
    main()
