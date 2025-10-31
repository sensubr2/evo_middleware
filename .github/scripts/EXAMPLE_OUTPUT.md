# L3 Workflow Failure Analysis Report

**Analysis Period:** 2025-10-23 to 2025-10-28
**Total Workflow Runs Analyzed:** 6

## Summary

- **Continuous Failures:** 3 jobs (failed in ≥80% of runs)
- **Intermittent Failures:** 8 jobs (failed in <80% of runs)

## Tataplay Project

### Continuous Failures (2 jobs)

These jobs failed consistently across most runs:

| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHDHEVC_IVY | 6 | 6 | 100.0% | F → F → F → F → F |
| vSTB_ZapHD_Nova | 5 | 6 | 83.3% | F → F → P → F → F |

### Intermittent Failures (5 jobs)

These jobs failed occasionally:

| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHD_Phoenix1 | 4 | 6 | 66.7% | F → F → P → P → F |
| vSTB_ZapHD_Phoenix3 | 3 | 6 | 50.0% | F → P → F → P → F |
| vSTB_PVRHD_Leo | 3 | 6 | 50.0% | P → F → P → F → F |
| vSTB_ZapHD_Panna | 2 | 6 | 33.3% | P → P → F → P → F |
| HW_PVRHD_Leo | 1 | 6 | 16.7% | P → P → P → P → F |

## Bein Project

### Continuous Failures (1 jobs)

These jobs failed consistently across most runs:

| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHD_Pace | 5 | 6 | 83.3% | F → F → F → P → F |

### Intermittent Failures (3 jobs)

These jobs failed occasionally:

| Job Name | Failure Count | Total Runs | Failure Rate | Recent History |
|----------|---------------|------------|--------------|----------------|
| vSTB_ZapHD_Tch | 4 | 6 | 66.7% | F → F → P → F → P |
| vSTB_DvrliteType1.5HD_Humax | 2 | 6 | 33.3% | P → F → P → P → F |
| vSTB_PVRHD_Tch | 1 | 6 | 16.7% | P → P → P → F → P |

---

### Legend

- **F**: Failed
- **P**: Passed
- **Recent History**: Shows the last 5 runs from most recent to oldest
- **Continuous Failure**: Job failed in ≥80% of runs
- **Intermittent Failure**: Job failed in <80% of runs

