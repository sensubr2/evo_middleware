# evo_middleware — Repository README

This repository contains the evo_middleware stack along with all GitHub-specific configurations, CI/CD workflows, automation scripts, and custom Copilot agent definitions.

---

## 🧑‍💻 Developer Guide

Mandatory reading before opening a PR. Follow every steps.

### Step 1 — Branching

- Create your branch from `dev` for features and `fix/<desc>` branches, or from `master` for hot-fixes only.
- Naming convention: `feat/<short-description>` for features, `fix/<short-description>` for bug fixes.
- Keep branches short-lived; rebase on `dev` before raising a PR.
- `master` is protected — changes reach it only via fully-approved, CI-green PRs.

### Step 2 — Design & Documentation

- Before writing code, document your design: component interactions, data flows, and any API changes.
- Use `@code-designer-agent` to generate component diagrams and data-flow documentation.
- For any new feature, create or update the corresponding design doc under `docs/`.
- For test additions, use `@l1-writer-agent`, `@l2-writer-agent`, or `@l3-writer-agent` to scaffold test documentation.
- Documentation must be included in the same PR as the code change — no doc-debt allowed.

### Step 3 — Agent Usage
The following custom Copilot agents are available in this repository. Invoke them via GitHub Copilot Chat using `@<agent-name>`.
| Agent | Purpose |
|-------|---------|
| `agent-creator` | Create new Copilot agents or upgrade existing ones to current standards and best practices |
| `code-analyser-agent` | Crash analysis, defect detection, CI log triage, and root-cause investigation |
| `code-designer-agent` | Generate comprehensive design documentation with component and data-flow diagrams |
| `code-writer-agent` | End-to-end feature development — from requirements through implementation and test integration |
| `l1-writer-agent` | Generate, review, and document L1 unit tests (GTest / CMake) |
| `l2-writer-agent` | Generate, review, and document L2 component-level integration tests |
| `l3-writer-agent` | Generate, review, document, and validate L3 end-to-end vSTB / HW tests |
| `workflow-agent` | Manage, analyse, and optimise GitHub Actions workflows |

### Step 4 — PR Creation

- PR title must follow the enforced convention: `<prefix>: <short description>`.
  - `feat:` — new feature or capability
  - `fix:` — bug fix
  - `test:` — test-only changes (L1 / L2 / L3)
  - `workflow:` — GitHub Actions workflow changes
  - `agent:` — custom Copilot agent changes
  - `docs:` — documentation-only changes
  - `chore:` — maintenance, dependency bumps, refactoring
  - `codeQL:` — CodeQL / security scan changes
  - `l1:` / `l2:` / `l3:` — test-level-specific changes
  - `story:` — story or feature narrative
  - `[STBSW-NNN]` / `[CR-NNN]` / `[IPDTH-NNN]` / `[EVOFOUTATASKY-NNN]` — JIRA ticket reference
- Non-compliant PR titles are automatically blocked by `pr_checks`.
- Do not open as a draft unless work is still in progress — draft PRs are blocked from merging.
- Never introduce GitHub-hosted runners (`ubuntu-latest`, `macos-latest`, `windows-latest`) — runner cost is checked automatically on every PR.

### Step 5 — Review

- At least **1 approving review** from a designated code owner (see `CODEOWNERS`) is required before merge.
- Address or explicitly justify every review comment — do not leave unresolved threads.
- Re-request review after addressing all comments; do not merge until approval is re-confirmed.

### Step 6 — Test Layers

- **L1 — Unit Tests** — GTest tests live alongside source in `*_test.cpp` files. Every new function or class must have unit tests. Coverage is measured and reported automatically; maintain or improve it. Use `@l1-writer-agent` to scaffold or review.
- **L2 — Component Tests** — cover interaction between two or more components, built with CMake (+ `ivp_astro` for IVP flows). Each new integration point introduced in a PR requires at least one L2 test. Use `@l2-writer-agent` to scaffold or review.
- **L3 — System Tests (vSTB / HW)** — full end-to-end flows on virtual STBs (`_v` suffix targets) and real hardware, scoped per project (Tataplay, Bein, Airtel). When a feature affects STB behaviour, add or update the relevant L3 test cases. Daily runs cover the full matrix; PR runs cover a representative subset. Use `@l3-writer-agent` to scaffold, review, or validate.
- **L4 — Evo & IVP Build and Tests** —  HW STB evo builds, IVP firmware targets, Jenkins Sandbox, and Selenium UI tests. Triggered on every PR; build failures block merge.

### Step 7 — Workflow Pass

- All CI gates — L1, L2, L3, L4 — must be green before merge.
- `check_runner_cost` and `check_storage_cost` must pass; no GitHub-hosted runners permitted.
- If a workflow YAML is changed, run `python3 .github/scripts/validate_workflows.py` before pushing.
- Use `@workflow-agent` to diagnose failures or optimise workflow logic.
- Runner groups: `CICD` for standard build/test jobs; `CICD_HW` for hardware STB jobs; `CICD_debug` for debug/HEVC targets; `EngIT` for lightweight gate and cost-monitoring jobs.

---

## 🔀 Workflow Flow Diagrams

### PR Workflow

```mermaid
flowchart TD
    PR([Pull Request opened / updated])
    PR --> DC[detect_changes\nDetermine run_mode]
    DC --> PRC[pr_checks]
    DC --> CRC[check_runner_cost]
    DC --> CSC[check_storage_cost]

    subgraph L1_group [L1 — Unit Tests]
        L1T["l1_test · L1.yml\nAll components · cmake + GTest"] --> L1G[L1 gate]
    end

    subgraph L2_group [L2 — Component Tests]
        L2T["l2_test · L2.yml\nAll components · cmake + ivp_astro"] --> L2G[L2 gate]
    end

    subgraph L3_group [L3 — System Tests]
        L3TP["L3_Tataplay\ntszthm1_v, tsppb1_v"] --> L3G[L3 gate\npost PR comment]
        L3BE["L3_Bein\naszpb1_v, asppb2_v"] --> L3G
        L3AI["L3_Airtel\nbizkb1_v"] --> L3G
    end

    subgraph L4_group [L4 — HW and IVP Builds]
        L4TP["L4_Tataplay\nHW: tszskm4, tsppb2"] --> L4G[L4 gate\npost PR comment]
        L4BE["L4_Bein\nIVP: bnphykb1_IVP"] --> L4G
        L4AS["L4_Astro\nIVP: aophysb3/5, aozhykb1"] --> L4G
        L4EC["L4_EvoC\nSandbox + Selenium"] --> L4G
    end

    DC -->|run_mode: L1| L1_group
    DC -->|run_mode: L2| L2_group
    DC -->|run_mode: L3| L3_group
    DC -->|run_mode: L4| L4_group

    L1G --> DONE([PR checks complete])
    L2G --> DONE
    L3G --> DONE
    L4G --> DONE
```

### evo_mw Release Workflow

```mermaid
flowchart TD
    TRIGGER([Scheduled: 6:00 AM IST / Manual / Release tag agent])

    TRIGGER --> COLLECT[collect_workflow_info\nValidate trigger context\nGet or create release tag]

    COLLECT --> PR_A[pr_analysis\nPR Analysis — 1 day]
    COLLECT --> CHK_SRC[check_codeql_changes\nDetect source-code changes]
    COLLECT --> L1[L1_test_run\nL1 Unit Tests]
    COLLECT --> L2[L2_test_run\nL2 Component Tests]
    COLLECT --> L3TP[L3_Tataplay\nFull Tataplay vSTB + HW matrix]
    COLLECT --> L3BE[L3_Bein\nFull Bein vSTB matrix]
    COLLECT --> L3AI[L3_Airtel\nAirtel vSTB]

    CHK_SRC --> CODEQL_RPT[codeql_report_generation\nCodeQL Report — 1 day]
    CHK_SRC --> CODEQL_AN[codeql_analysis\nCodeQL Security Scan]

    L1 --> L1S[l1_test_summary\nL1 Test Summary]
    L2 --> L2S[l2_test_summary\nL2 Test Summary]

    L3TP & L3BE & L3AI --> L3S[l3_daily_summary\nConsolidate L3 CSVs\nTest Enablement Matrix]
    L3S --> L3FA[l3_failure_analysis\nL3 Failure Trend Analysis\nUpload PNG Graphs to Wiki]

    PR_A & CODEQL_RPT & L1S & L2S & L3S & L3FA & CHK_SRC --> RTR[release_tag_report\nConsolidated HTML Report\nEmail notification]

    RTR --> RCC[check_runner_cost\nRunner cost check]
    RTR --> CSC[check_storage_cost\nStorage cost check]

    CODEQL_AN -.->|parallel / advisory| RTR

    RCC & CSC --> DONE([evo_mw release complete])
```

---

## 🧠 Smart Workflow Handling

`detect_changes` analyses every PR's changed file paths and assigns a `run_mode`. Jobs that are not relevant to the change set are skipped (pass-through), keeping CI fast and resource-efficient.

### How `run_mode` is determined

```mermaid
flowchart TD
    PR([PR opened / updated]) --> DC[detect_changes]

    DC --> Q1{docs-only or\nyaml-only?}
    Q1 -->|yes| SKEL[run_mode = skeleton\nAll tests bypass\nRunner/Storage checks bypass]

    Q1 -->|no| Q2{Non-test source\ncode changed?}
    Q2 -->|yes| FULL[run_mode = full\nL1 + L2 + L3 + L4 run]

    Q2 -->|no| Q3{Which test\ndirs changed?}
    Q3 -->|L1 only| L1[run_mode = l1_only]
    Q3 -->|L2 only| L2[run_mode = l2_only]
    Q3 -->|L3 only| L3[run_mode = l3_only]
    Q3 -->|L4 only| L4[run_mode = l4_only]
    Q3 -->|L1 + L2| L1L2[run_mode = l1_l2]
    Q3 -->|L1 + L3| L1L3[run_mode = l1_l3]
    Q3 -->|L1 + L4| L1L4[run_mode = l1_l4]
    Q3 -->|L2 + L3| L2L3[run_mode = l2_l3]
    Q3 -->|L2 + L4| L2L4[run_mode = l2_l4]
    Q3 -->|L3 + L4| L3L4[run_mode = l3_l4]
    Q3 -->|L1+L2+L4| L1L2L4[run_mode = l1_l2_l4]
    Q3 -->|other combo| FULL
```

### Run-mode job matrix

✅ run = job executes
⏭ pass = job instantly passes (no CI cost)
⏭ skip = job skipped

| run_mode | Trigger | L1 | L2 | L3 | L4 | Runner | Storage |
|---|---|---|---|---|---|---|---|
| `skeleton` | docs-only or yaml-only | ⏭ | ⏭ | ⏭ | ⏭ | ⏭ | ⏭ |
| `full` | source code changed | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| `l1_only` | L1 files only | ✅ | ⏭ | ⏭ | ⏭ | ✅ | ✅ |
| `l2_only` | L2 files only | ⏭ | ✅ | ⏭ | ⏭ | ✅ | ✅ |
| `l3_only` | L3 files only | ⏭ | ⏭ | ✅ | ⏭ | ✅ | ✅ |
| `l4_only` | L4 workflow files | ⏭ | ⏭ | ⏭ | ✅ | ✅ | ✅ |
| `l1_l2` | L1 + L2 files | ✅ | ✅ | ⏭ | ⏭ | ✅ | ✅ |
| `l1_l3` | L1 + L3 files | ✅ | ⏭ | ✅ | ⏭ | ✅ | ✅ |
| `l1_l4` | L1 + L4 files | ✅ | ⏭ | ⏭ | ✅ | ✅ | ✅ |
| `l2_l3` | L2 + L3 files | ⏭ | ✅ | ✅ | ⏭ | ✅ | ✅ |
| `l2_l4` | L2 + L4 files | ⏭ | ✅ | ⏭ | ✅ | ✅ | ✅ |
| `l3_l4` | L3 + L4 files | ⏭ | ⏭ | ✅ | ✅ | ✅ | ✅ |
| `l1_l2_l4` | L1 + L2 + L4 | ✅ | ✅ | ⏭ | ✅ | ✅ | ✅ |

### File-path → test-level mapping

| Changed path pattern | Counts as |
|---|---|
| `evo_tools/L1Tests/**`, `.github/workflows/L1.yml` | L1 |
| `evo_tools/L2Tests/**`, `.github/workflows/L2.yml` | L2 |
| `evo_tools/droid/**`, `.github/scripts/trigger_jenkins*.py`, `.github/workflows/L3*.yml` | L3 |
| `.github/workflows/L4*.yml` | L4 |
| `**/*.md`, `docs/**`, `evo_mw_design_rst/**/*.rst`, `.github/**/*.md` | docs |
| `.github/workflows/*.yml` (none of the above) | yaml |
| Anything else | source code → `full` |

---

**Last Updated:** 2026-04-08
**Maintained By:** Workflow and development teams
