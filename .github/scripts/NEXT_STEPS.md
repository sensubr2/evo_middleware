# Next Steps - Target Summary Chart & Wiki Management

## ✅ What Has Been Completed

### 1. Target Summary Line Chart Size Fix
- **Chart dimensions increased**: 16×11 → 20×14 inches (+25% width, +27% height)
- **All font sizes improved** for better readability
- **File modified**: `.github/scripts/analyze_l3_workflow_failures.py`
- **Testing**: All tests passed (3/3)
- **Status**: ✅ Ready for deployment

### 2. Wiki Cleanup Automation
- **Script created**: `cleanup_wiki_pages.py` with full automation
- **Documentation**: Comprehensive guides provided
- **Testing**: Script validated and working
- **Status**: ✅ Ready to use

## 📋 Immediate Next Steps

### Step 1: Review and Merge This PR

1. Review the changes in this PR
2. Check the files modified/created:
   - `analyze_l3_workflow_failures.py` - Chart size increase
   - `cleanup_wiki_pages.py` - Wiki cleanup tool
   - Documentation files - Complete guides
   - `test_target_summary_chart.py` - Test validation

3. If satisfied, merge the PR to master/main branch

### Step 2: Verify Chart Size Improvements

**Option A - Wait for Scheduled Run (Recommended):**
- Next scheduled run: **11:15 PM IST (17:45 UTC)** daily
- Workflow will automatically run and generate new charts
- Check the HTML report for improved chart visibility

**Option B - Manual Trigger (For Immediate Testing):**
```bash
# Go to GitHub Actions
# Navigate to: https://github.com/synamedia-evo-sw/evo_middleware/actions/workflows/agent_release_tag_report.yml
# Click "Run workflow" button
# Leave defaults and click "Run workflow"
# Wait for completion (~30-60 minutes)
```

### Step 3: Download and Review Charts

After workflow completes:
1. Go to the workflow run
2. Find "Artifacts" section
3. Download "l3-failure-analysis" artifact
4. Extract and check PNG files:
   - `target_summary_line_chart_*.png` - Should be larger (20×14)
   - File sizes should be ~70-100KB
   - All text should be clearly readable

### Step 4: Wiki Cleanup (Optional)

**If you want to clean up old wiki pages:**

```bash
# Clone the wiki repository
git clone https://github.com/synamedia-evo-sw/evo_middleware.wiki.git wiki_repo
cd wiki_repo

# Preview what will be deleted (DRY RUN - safe to run)
python3 ../.github/scripts/cleanup_wiki_pages.py . --keep-days 30 --dry-run

# Review the output, then if happy:
python3 ../.github/scripts/cleanup_wiki_pages.py . --keep-days 30

# Commit and push changes
git add .
git commit -m "Clean up L3 metrics pages older than 30 days"
git push
```

**If you don't need cleanup:**
- Skip this step
- Wiki will continue to accumulate daily pages
- Can clean up later when needed

## 🔍 Verification Checklist

After the next workflow run, verify:

- [ ] Workflow completed successfully
- [ ] Charts are generated in artifacts
- [ ] Chart PNG files are larger (~70-100KB vs previous size)
- [ ] Charts are 20×14 inches (check image properties)
- [ ] Text in charts is more readable
- [ ] HTML report includes the charts
- [ ] Wiki pages are created with new charts
- [ ] Email report contains improved charts

## 📊 What to Expect

### Chart Improvements You'll See:
- **Larger canvas**: More space for data points
- **Better spacing**: Data points won't overlap
- **Clearer labels**: All text will be larger
- **Professional appearance**: Better proportions

### Before vs After Comparison:
```
BEFORE (16×11):                   AFTER (20×14):
- Cramped data points            - Well-spaced data points
- Small, hard-to-read labels     - Clear, readable labels
- Overlapping text               - No overlapping
- Tight layout                   - Comfortable layout
```

## 🛠️ Troubleshooting

### If charts don't generate:
1. Check workflow logs for errors
2. Verify matplotlib is installed (should be in requirements.txt)
3. Check Python version (needs 3.9+)

### If charts are still too small:
1. Verify the PR was merged
2. Check that workflow is running from master branch
3. Confirm analyze_l3_workflow_failures.py has the new size (20, 14)

### If wiki cleanup fails:
1. Ensure you have write access to wiki
2. Check that you're in the wiki repository directory
3. Verify the script path is correct
4. Try dry-run mode first to diagnose issues

## 📞 Support

### Resources:
- **Chart documentation**: See inline comments in `analyze_l3_workflow_failures.py`
- **Wiki guide**: Read `WIKI_CLEANUP_README.md`
- **Implementation details**: Check `IMPLEMENTATION_SUMMARY.md`
- **Script help**: Run `cleanup_wiki_pages.py --help`

### If you need help:
1. Check workflow logs: https://github.com/synamedia-evo-sw/evo_middleware/actions
2. Review documentation files in `.github/scripts/`
3. Contact DevOps team
4. Open an issue in the repository

## 📅 Ongoing Maintenance

### Weekly:
- Monitor workflow runs for failures
- Check that charts are generating correctly

### Monthly:
- Run wiki cleanup to keep pages manageable
- Review chart appearance for any issues
- Update retention policy if needed (default: 30 days)

### As Needed:
- Adjust chart size if data volume increases
- Update font sizes if readability issues arise
- Modify cleanup script for different retention periods

## 🎯 Success Criteria

You'll know the implementation is successful when:
- ✅ Charts in HTML reports are noticeably larger
- ✅ All text labels are clearly readable
- ✅ No overlapping data points or labels
- ✅ Wiki pages have the improved charts
- ✅ Email reports show larger, clearer charts
- ✅ User feedback is positive on chart visibility

## 📝 Summary

**Current Status**: ✅ All code changes complete and tested

**What you need to do**:
1. Merge this PR
2. Wait for/trigger next workflow run
3. Verify improved charts
4. Optionally clean up old wiki pages

**Estimated time to complete**:
- Merge: 5 minutes
- First workflow run: 30-60 minutes
- Verification: 10 minutes
- Wiki cleanup (optional): 10 minutes

**Total**: ~1-2 hours for full completion

## 🚀 Ready to Proceed

All code is ready. The implementation is:
- ✅ Minimal and surgical
- ✅ Fully tested
- ✅ Well documented
- ✅ Backward compatible
- ✅ Ready to merge

**Next action**: Review and merge this PR!

---

*For detailed information, see:*
- `WIKI_CLEANUP_README.md` - Complete wiki management guide
- `IMPLEMENTATION_SUMMARY.md` - Full technical details
- Inline code comments - Technical implementation notes
