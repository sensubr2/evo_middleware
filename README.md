# evo_middleware 

## CI/CD Workflows

This repository includes intelligent conditional workflow execution to optimize CI/CD run times:

- **Smart triggering** based on file changes (YAML-only, L1-only, L3-only, or full runs)
- **Pass-through jobs** for skipped workflows to maintain validation structure
- **Reduced run times** of 50-95% for targeted changes

📖 **[Learn more about Conditional Workflow Execution](./.github/CONDITIONAL_WORKFLOW_EXECUTION.md)**

### Related Documentation

- [Conditional Workflow Execution](./.github/CONDITIONAL_WORKFLOW_EXECUTION.md) - Smart workflow triggering details
- [Workflow Analysis](./.github/README_WORKFLOW_ANALYSIS.md) - L3 failure analysis tools
- [DocAgent](./.github/README_NIGHTLY_ANALYSIS.md) - Automated verification of L1/L3 test documentation
- [Iteration Tracking Agent](./.github/README_ITERATION_TRACKING.md) - Track issues across iterations with completion and PR statistics

---

## Workflow Details

### PR Workflow (`pull_request_workflow.yml`)

Triggered on every pull request to `master` or `dev`. Detects changed files and conditionally runs only the relevant test levels.

| Level | Job | Project | Target | Type | Runner |
|-------|-----|---------|--------|------|--------|
| Setup | detect_changes | — | — | File change detection | EngIT |
| Setup | pr_checks | — | — | PR title & draft check | EngIT |
| Setup | check_runner_cost | — | — | Cost monitoring | EngIT |
| Setup | check_storage_cost | — | — | Artifact storage check | EngIT |
| **L1** | l1_test → Build All Components | All middleware components | All components (cmake) | Unit test build | CICD group |
| **L1** | l1_test → Run Tests and Generate Coverage | All middleware components | All components (GTest XML) | Unit test execution & coverage | CICD group |
| **L1** | L1 (gate) | — | — | Gate: checks l1_test result | EngIT |
| **L2** | l2_test → Build and Test L2 Components | All middleware components | All components (cmake, ivp_astro) | Component integration tests | CICD group |
| **L2** | L2 (gate) | — | — | Gate: checks l2_test result | EngIT |
| **L3** | L3_Tataplay → vSTB_ZapHD_Panna | Tataplay | tszthm1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_PVRHD_Aslan | Tataplay | tsppb1_v | vSTB – PVR | CICD group |
| **L3** | L3_Bein → vSTB_Type1_HD_Zapper_Pace | Bein | aszpb1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Bein → vSTB_PVR_Pace | Bein | asppb2_v | vSTB – PVR | CICD group |
| **L3** | L3_Airtel → vSTB_Kaon_7325 | Airtel | bizkb1_v | vSTB – Zapper | CICD group |
| **L3** | L3 (gate) | — | — | Gate: consolidates L3 results & posts PR comment | EngIT |
| **L4** | L4_Tataplay → HDZap_IVY_HEVC | Tataplay | tszskm4 | HW build – Zapper (HEVC on) | CICD_HW group |
| **L4** | L4_Tataplay → PVRHD_Leo | Tataplay | tsppb2 | HW build – PVR | CICD_HW group |
| **L4** | L4_Bein → Bein_IVP_BCM72180 | Bein | bnphykb1_IVP | IVP build | CICD group |
| **L4** | L4_Astro → Astro_C_UltraV1_BCM7271 | Astro | aophysb3_IVP | IVP build | CICD group |
| **L4** | L4_Astro → Astro_C_UltraV2_BCM72180 | Astro | aophysb5_IVP | IVP build | CICD group |
| **L4** | L4_Astro → Astro_C_Ulti_73571 | Astro | aozhykb1_IVP | IVP build | CICD group |
| **L4** | L4_EvoC → Sandbox | EvoC | IVP_DTH_Client_Evo_Middleware_SandBox (Jenkins) | Jenkins sandbox build | EngIT |
| **L4** | L4_EvoC → Sandbox_Selenium_Tests | EvoC | Astro, Bein (Jenkins selenium) | Selenium UI tests | EngIT |
| **L4** | L4 (gate) | — | — | Gate: consolidates L4 results & posts PR comment | EngIT |

---

### Daily Workflow (`L3_DailyRun.yml`)

Triggered manually or via the release tag agent workflow. Runs an extended set of L3 vSTB and HW targets across all projects.

| Level | Job | Project | Target | Type | Runner |
|-------|-----|---------|--------|------|--------|
| **L3** | L3_Tataplay → vSTB_ZapHDHEVC_IVY | Tataplay | tszskm4_v | vSTB – Zapper (HEVC off) | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_Nova | Tataplay | tszths3_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_Phoenix1 | Tataplay | tszskm1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_Panna | Tataplay | tszthm1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_T51 | Tataplay | tszhub1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_T52 | Tataplay | tszhub2_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_Jupiter | Tataplay | tszths1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_Jade | Tataplay | tszhb1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_Zoran | Tataplay | tszsz1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_ZapHD_Kaon | Tataplay | tszkb1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Tataplay → vSTB_PVRHD_Leo | Tataplay | tsppb2_v | vSTB – PVR | CICD group |
| **L3** | L3_Tataplay → vSTB_PVRHD_Aslan | Tataplay | tsppb1_v | vSTB – PVR | CICD group |
| **L3** | L3_Tataplay HW → HW_ZapHD_Nova | Tataplay | tszths3 | HW – Zapper | CICD_HW group |
| **L3** | L3_Tataplay HW → HW_PVRHD_Leo | Tataplay | tsppb2 | HW – PVR | CICD_HW group |
| **L3** | L3_Tataplay HW → HW_ZapHDHEVC_IVY | Tataplay | tszskm4 | HW – Zapper (HEVC on) | CICD_debug group |
| **L3** | L3_Bein → vSTB_ZapHD_Pace | Bein | aszpb1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Bein → vSTB_ZapHD_Tch | Bein | asztb1_v | vSTB – Zapper | CICD group |
| **L3** | L3_Bein → vSTB_DvrliteType1.5HD_Humax | Bein | asphb1_v | vSTB – DVRLite | CICD group |
| **L3** | L3_Bein → vSTB_DvrliteType1.5HD_Tch | Bein | asptb3_v | vSTB – DVRLite | CICD group |
| **L3** | L3_Bein → vSTB_DvrliteType2HD_Tch | Bein | asptb2_v | vSTB – DVRLite | CICD group |
| **L3** | L3_Bein → vSTB_PVRHD_Pace | Bein | asppb2_v | vSTB – PVR | CICD group |
| **L3** | L3_Bein → vSTB_PVRHD_Tch | Bein | asptb4_v | vSTB – PVR | CICD group |
| **L3** | L3_Airtel → vSTB_Kaon_7325 | Airtel | bizkb1_v | vSTB – DVRLite | CICD group |
| Summary | summary | — | — | Consolidate CSVs & post step summary | CICD group |

---

## Workflow Flow Diagrams

### PR Workflow

```mermaid
flowchart TD
    PR([Pull Request opened / updated])
    PR --> DC[detect_changes\nDetermine run_mode]
    DC --> PRC[pr_checks]
    DC --> CRC[check_runner_cost]
    DC --> CSC[check_storage_cost]

    DC -->|run_mode includes L1| L1T["l1_test\n(L1.yml)\nAll components\ncmake build + GTest"]
    L1T --> L1G[L1 gate]

    DC -->|run_mode includes L2| L2T["l2_test\n(L2.yml)\nAll components\ncmake + ivp_astro"]
    L2T --> L2G[L2 gate]

    DC -->|run_mode includes L3| L3TP["L3_Tataplay\nvSTB: tszthm1_v, tsppb1_v"]
    DC -->|run_mode includes L3| L3BE["L3_Bein\nvSTB: aszpb1_v, asppb2_v"]
    DC -->|run_mode includes L3| L3AI["L3_Airtel\nvSTB: bizkb1_v"]
    L3TP & L3BE & L3AI --> L3G[L3 gate\nConsolidate + post PR comment]

    DC -->|run_mode includes L4| L4TP["L4_Tataplay\nHW: tszskm4, tsppb2"]
    DC -->|run_mode includes L4| L4BE["L4_Bein\nIVP: bnphykb1_IVP"]
    DC -->|run_mode includes L4| L4AS["L4_Astro\nIVP: aophysb3/5_IVP, aozhykb1_IVP"]
    DC -->|run_mode includes L4| L4EC["L4_EvoC\nSandbox + Selenium\n(Jenkins)"]
    L4TP & L4BE & L4AS & L4EC --> L4G[L4 gate\nConsolidate + post PR comment]

    L1G & L2G & L3G & L4G --> DONE([PR checks complete])
```

### Daily Workflow

```mermaid
flowchart TD
    TRIGGER([Manual trigger / Release tag agent\nat 6:00 AM IST])

    TRIGGER --> L3TP_D["L3_Tataplay Daily\nvSTB: tszskm4_v, tszths3_v, tszskm1_v,\ntszthm1_v, tszhub1/2_v, tszths1_v,\ntszhb1_v, tszsz1_v, tszkb1_v,\ntsppb2_v, tsppb1_v\nHW: tszths3, tsppb2, tszskm4"]
    TRIGGER --> L3BE_D["L3_Bein Daily\nvSTB: aszpb1_v, asztb1_v,\nasphb1_v, asptb3_v, asptb2_v,\nasppb2_v, asptb4_v"]
    TRIGGER --> L3AI_D["L3_Airtel Daily\nvSTB: bizkb1_v"]

    L3TP_D & L3BE_D & L3AI_D --> SUM["summary\nConsolidate CSVs\nPost step summary\nGenerate test enablement matrix"]

    SUM --> DONE([Daily run complete])
```
