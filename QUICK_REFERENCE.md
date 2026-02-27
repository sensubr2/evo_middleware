# Quick Reference: Workflows & Agents

**Repository:** synamedia-evo-sw/evo_middleware  
**Total Workflows:** 48 | **Total Agents:** 12  
**Generated:** 2026-02-25

---

## Workflows by Category

| Category | Count | Grade | Key Issues |
|----------|-------|-------|------------|
| **Test (L1-L4)** | 26 | B+ | Need build caching, vSTB pool warming |
| **Agent Workflows** | 7 | A- | CodeQL needs caching |
| **Quality/Security** | 5 | A- | Cppcheck tool pre-install |
| **Infrastructure** | 10 | A | Well-optimized |

**Cost:** $0/month (100% self-hosted runners ✅)

---

## Agents by Category

| Category | Count | Grade | Status |
|----------|-------|-------|--------|
| **Development** | 2 | A | Excellent (recently optimized) |
| **Test Writers** | 3 | A | Comprehensive L1/L2/L3 coverage |
| **Analysis** | 1 | A | Strong crash/defect analysis |
| **Infrastructure** | 2 | A | Workflow + agent management |
| **Supporting** | 4 | A | Documentation & standards |

**Character Usage:** All within limits (6.9% - 56.7%) ✅

---

## Top 10 Most Important Workflows

1. **agent_release_tag_report.yml** - Daily orchestrator (release + tests + reports)
2. **L3_DailyRun.yml** - Daily integration test orchestrator
3. **pr_checks.yml** - PR validation orchestrator
4. **L1.yml** - Unit tests
5. **L2.yml** - Component integration tests
6. **L3_tataplay_*.yml** - Tataplay integration suite (4 workflows)
7. **codeql_scan.yml** - Security scanning
8. **agent_codeQL_alert.yml** - Nightly security analysis
9. **workflow_yaml_validation.yml** - Workflow validation
10. **artifact_cleanup.yml** - Resource management

---

## Top 6 Most Important Agents

1. **code-writer-agent** - Primary development orchestrator
2. **l3-writer-agent** - L3 testing + failure analysis
3. **workflow-agent** - CI/CD management
4. **code-designer-agent** - Design documentation
5. **l2-writer-agent** - Component integration tests
6. **code-analyser-agent** - Crash/defect analysis

---

## Quick Stats

### Workflows
- **Fastest:** pr_template_check.yml (< 1 min)
- **Slowest:** L4_tataplay_hw.yml (30+ min, by design)
- **Most Complex:** agent_release_tag_report.yml (orchestrates 10+ jobs)
- **Most Critical:** L3_DailyRun.yml (integration validation)

### Agents
- **Most Optimized:** code-writer-agent (2,069 chars, 6.9%)
- **Largest:** code-designer-agent (~17,000 chars, 56.7%)
- **Most Used:** code-writer-agent (primary orchestrator)
- **Most Specialized:** l1-writer-agent (used in ~5% of cases)

---

## Efficiency Grades

### Workflows: B+ (Good with optimization opportunities)
**Strengths:**
- ✅ 100% self-hosted ($0/month)
- ✅ 73% use concurrency controls
- ✅ 46% reusable workflows

**Top 5 Optimizations:**
1. Build caching (10-15 min savings)
2. vSTB pool warming (6-8 min savings)
3. Shared CodeQL artifacts (10 min savings)
4. Add timeouts (20 workflows)
5. Pre-install tools (2-3 min savings)

**Potential Savings: 20-30 min per run**

### Agents: A (Excellent)
**Strengths:**
- ✅ All within character limits
- ✅ Clear delegation patterns
- ✅ Recently optimized (v6.1)
- ✅ Comprehensive coverage
- ✅ Minimal duplication

**Maintenance:**
- Monitor character growth
- Track usage patterns
- Apply agent-creator as needed

---

## When to Use Which Agent?

### Development Tasks
- **Feature implementation** → code-writer-agent
- **Complex design (>5 components)** → code-designer-agent
- **Simple design** → code-writer-agent (direct)

### Testing Tasks
- **L1 tests (most cases)** → code-writer-agent (direct)
- **L1 tests (complex/batch)** → l1-writer-agent
- **L2 component tests** → l2-writer-agent
- **L3 integration tests** → l3-writer-agent
- **L3 failure analysis** → l3-writer-agent

### Analysis Tasks
- **Crash analysis** → code-analyser-agent
- **Memory leaks** → code-analyser-agent
- **Log parsing** → code-analyser-agent
- **Defect detection** → code-analyser-agent

### Infrastructure Tasks
- **Create/modify workflows** → workflow-agent
- **Analyze workflow failures** → workflow-agent
- **Create/optimize agents** → agent-creator

---

## For Detailed Information

📄 **[WORKFLOWS_AND_AGENTS_SUMMARY.md](./WORKFLOWS_AND_AGENTS_SUMMARY.md)**
   - Complete list with purposes and efficiency assessments
   - Quick navigation and categorization

📊 **[WORKFLOW_ANALYSIS_COMPLETE.md](./WORKFLOW_ANALYSIS_COMPLETE.md)**
   - Deep dive into all 48 workflows
   - Optimization recommendations with time savings
   - Runner usage and cost analysis

🤖 **[AGENT_ANALYSIS_COMPLETE.md](./AGENT_ANALYSIS_COMPLETE.md)**
   - Comprehensive agent capabilities
   - Character count tracking
   - Usage patterns and efficiency metrics

---

**Quick Takeaway:**
- **Workflows:** Solid foundation, implement caching for 20-30 min savings
- **Agents:** Excellent state, continue current approach
- **Cost:** $0/month (perfect! Keep 100% self-hosted)
- **Overall:** B+ to A grade infrastructure

