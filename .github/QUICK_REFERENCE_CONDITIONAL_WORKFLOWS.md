# Conditional Workflow Quick Reference

## 🎯 Run Mode Decision Tree

```
Changed Files?
│
├─ ONLY .github/workflows/*.yml
│  └─> SKELETON MODE
│     ├─ PR Checks: ✅ RUN
│     ├─ L1/L2: ⏭️ SKIP
│     ├─ L3/L4: ⏭️ SKIP
│     └─ Time: ~3 min (~95% savings)
│
├─ ONLY documentation files (*.md)
│  └─> SKELETON MODE
│     ├─ PR Checks: ✅ RUN
│     ├─ L1/L2: ⏭️ SKIP
│     ├─ L3/L4: ⏭️ SKIP
│     └─ Time: ~3 min (~95% savings)
│
├─ ONLY evo_tools/L1Tests/*
│  └─> L1 ONLY MODE
│     ├─ PR Checks: ✅ RUN
│     ├─ L1/L2: ✅ RUN
│     ├─ L3/L4: ⏭️ SKIP
│     └─ Time: ~20 min (~67% savings)
│
├─ ONLY L3 related files
│  │  • evo_tools/droid/*
│  │  • .github/scripts/trigger_jenkins.py
│  │  • .github/scripts/monitor_downstream.py
│  │  • .github/workflows/L3*.yml
│  └─> L3 ONLY MODE
│     ├─ PR Checks: ✅ RUN
│     ├─ L1/L2: ⏭️ SKIP
│     ├─ L3/L4: ✅ RUN
│     └─ Time: ~30 min (~50% savings)
│
└─ ANYTHING ELSE
   └─> FULL MODE
      ├─ PR Checks: ✅ RUN
      ├─ L1/L2: ✅ RUN
      ├─ L3/L4: ✅ RUN
      └─ Time: ~60 min (full run)
```

## 📋 File Pattern Reference

### YAML Files (Skeleton Mode)
```
.github/workflows/*.yml
```

### Documentation Files (Skeleton Mode)
```
*.md
README.md
.github/*.md
docs/*.md
```

### L1 Test Files (L1 Only Mode)
```
evo_tools/L1Tests/**/*
```

### L3 Test Files (L3 Only Mode)
```
evo_tools/droid/**/*
.github/scripts/trigger_jenkins.py
.github/scripts/monitor_downstream.py
.github/scripts/generate_summary.py
.github/scripts/parse_daily_run.py
.github/scripts/vstb_test.py
.github/scripts/target_build.py
.github/workflows/L3*.yml
```

### All Other Files (Full Mode)
Everything else triggers full test execution as a safe default.

## 🔍 How to Check Your PR's Run Mode

1. Go to your PR's "Checks" tab
2. Open the "Pull Request Workflow" run
3. Click on the "Detect File Changes" job
4. Look for the run mode message:

```
🎯 Run Mode: SKELETON - YAML-only changes detected
🎯 Run Mode: L1 ONLY - Only L1 test changes detected
🎯 Run Mode: L3 ONLY - Only L3 test changes detected
🎯 Run Mode: FULL - Running all tests
```

## ⚡ Expected Time Savings

| Your Changes | Run Mode | Time | Savings |
|--------------|----------|------|---------|
| Fix workflow YAML | SKELETON | ~3 min | 95% ⚡️ |
| Update documentation | SKELETON | ~3 min | 95% ⚡️ |
| Update L1 tests | L1 ONLY | ~20 min | 67% ⚡️ |
| Update L3 tests | L3 ONLY | ~30 min | 50% ⚡️ |
| Update core code | FULL | ~60 min | 0% |

## 🚦 Job Status Meanings

| Status | Meaning |
|--------|---------|
| ✅ Success (Run) | Job executed and passed |
| ✅ Success (Skip) | Job skipped, passed through |
| ⏭️ Skipped | Job conditionally skipped |
| ❌ Failure | Job executed and failed |
| ⚠️ Warning | Job completed with warnings |

## 💡 Common Scenarios

### Scenario: "I only changed a workflow file, why is it taking so long?"

**Check:** Did you change other files too? Mixed changes trigger FULL mode.

**Solution:** Separate workflow changes into a dedicated PR.

### Scenario: "My L1 tests are skipping but I changed L1 test files"

**Check:** Did you also change L3-related files? This triggers FULL mode.

**Solution:** This is correct behavior - all tests run for mixed changes.

### Scenario: "I want to force all tests to run"

**Options:**
1. Add a trivial change to core code (e.g., add a comment)
2. Use manual workflow dispatch for specific test levels
3. Wait for scheduled full runs

### Scenario: "Tests are failing but showing as skipped"

**Check:** This shouldn't happen. File an issue if you see this.

**Solution:** Skipped jobs always pass through successfully.

## 📚 More Information

- **Full Documentation**: [CONDITIONAL_WORKFLOW_EXECUTION.md](./CONDITIONAL_WORKFLOW_EXECUTION.md)
- **Test Plan**: [TEST_PLAN_CONDITIONAL_WORKFLOWS.md](./TEST_PLAN_CONDITIONAL_WORKFLOWS.md)
- **Main README**: [README.md](../README.md)

## 🆘 Getting Help

1. Check the workflow run logs
2. Review the "Changed files" list in detect_changes job
3. Read the full documentation
4. Ask in #ci-cd Slack channel
5. File an issue with workflow run URL

---

**Pro Tip:** Keep PRs focused on one area (workflows, L1 tests, L3 tests, or code) to maximize time savings! 🚀
