# Target Summary Line Chart - Visual Preview

## How the New Charts Will Look in the HTML Report

This document provides a visual representation of what the Target Summary Line Charts will look like after this PR is merged.

---

## Section Header in Report

### 📊 Target Summary Line Charts

Daily test count trends for each project showing Total, Pass, and Fail counts over the analysis period.  
Each project has its own line chart with three lines (Blue=Total, Green=Pass, Red=Fail).

---

## Example Chart for Airtel Project

### Chart Title: **Airtel - Target Summary (Total/Pass/Fail Trends)**

```
Y-axis: Test Count
│
120├─────────────────────────────────────────────────────
   │                                            ●112      Total Line (Blue)
110├────────────────────────────────────────●─┘          with circle markers
   │                                    ●100
100├─────────────────────────────────┘                   
   │                          ●92
90 ├──────────────────────┘
   │               ●85
80 ├───────────┘
   │    ●78
70 ├─┘
   │
60 ├─────────────────────────────────────────────────────
   │                                        ■105          Pass Line (Green)
50 ├─────────────────────────────────────■─┘            with square markers
   │                              ■95
40 ├───────────────────────────┘
   │                    ■88
30 ├─────────────────┘
   │          ■82
20 ├───────┘
   │   ■75
10 ├─┘
   │
5  ├─────────────────────────────────────────────────────
   │                                         ▲7           Fail Line (Red)
   │                                  ▲5                  with triangle markers
   │                           ▲5
   │                    ▲4
   │             ▲3
   │      ▲3
   │  ▲3
0  ├─────────────────────────────────────────────────────
   └──┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬──> X-axis
     01-04 01-05 01-06 01-07 01-08 01-09 01-10 01-11
                        Date (MM-DD)

Legend:
  ● = Total (Blue line with circle markers) - Shows Pass + Fail
  ■ = Pass (Green line with square markers) - Shows passing tests
  ▲ = Fail (Red line with triangle markers) - Shows failing tests
```

**Key Visual Features:**
- **Value Labels:** Each data point shows the exact count in a colored box
- **Grid Lines:** Horizontal grid lines for easier reading
- **Different Colors:** Blue (#1f77b4), Green (#28a745), Red (#dc3545)
- **Different Markers:** Circles, Squares, Triangles for easy distinction
- **Analysis Period:** Shown at bottom of chart

---

## Example Chart for Bein Project

### Chart Title: **Bein - Target Summary (Total/Pass/Fail Trends)**

```
Y-axis: Test Count
│
60 ├─────────────────────────────────────────────────────
   │                                            ●58      Total (Blue)
55 ├────────────────────────────────────────●─┘          
   │                                ●52
50 ├─────────────────────────────┘
   │                    ●48
45 ├─────────────────┘
   │          ●44
40 ├───────┘
   │   ●40
35 ├─┘
   │
30 ├─────────────────────────────────────────────────────
   │                                         ■55          Pass (Green)
25 ├──────────────────────────────────────■─┘
   │                               ■50
20 ├────────────────────────────┘
   │                   ■46
15 ├────────────────┘
   │         ■42
10 ├──────┘
   │  ■38
5  ├┘
   │
3  ├─────────────────────────────────────────────────────
   │                                          ▲3          Fail (Red)
   │                                  ▲2
   │                          ▲2
   │                  ▲2
   │          ▲2
   │   ▲2
0  ├─────────────────────────────────────────────────────
   └──┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬──> X-axis
     01-04 01-05 01-06 01-07 01-08 01-09 01-10 01-11
                        Date (MM-DD)
```

---

## Example Chart for Tataplay Project

### Chart Title: **Tataplay - Target Summary (Total/Pass/Fail Trends)**

```
Y-axis: Test Count
│
80 ├─────────────────────────────────────────────────────
   │                                            ●76      Total (Blue)
75 ├────────────────────────────────────────●─┘          
   │                                ●72
70 ├─────────────────────────────┘
   │                    ●68
65 ├─────────────────┘
   │          ●64
60 ├───────┘
   │   ●60
55 ├─┘
   │
50 ├─────────────────────────────────────────────────────
   │                                         ■74          Pass (Green)
45 ├──────────────────────────────────────■─┘
   │                               ■70
40 ├────────────────────────────┘
   │                   ■66
35 ├────────────────┘
   │         ■62
30 ├──────┘
   │  ■58
25 ├┘
   │
3  ├─────────────────────────────────────────────────────
   │                                          ▲2          Fail (Red)
   │                                  ▲2
   │                          ▲2
   │                  ▲2
   │          ▲2
   │   ▲2
0  ├─────────────────────────────────────────────────────
   └──┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬──> X-axis
     01-04 01-05 01-06 01-07 01-08 01-09 01-10 01-11
                        Date (MM-DD)
```

---

## What You'll See in the HTML Report

### Report Structure:

```
┌────────────────────────────────────────────────────────────┐
│ ### 📊 Target Summary Line Charts                          │
│                                                             │
│ Daily test count trends for each project showing Total,    │
│ Pass, and Fail counts over the analysis period.            │
│ Each project has its own line chart with three lines       │
│ (Blue=Total, Green=Pass, Red=Fail).                        │
│                                                             │
│ #### Airtel                                                 │
│ ┌──────────────────────────────────────────────────────┐   │
│ │                                                       │   │
│ │      [Airtel Line Chart PNG Embedded Here]           │   │
│ │      - Blue line with circles (Total)                │   │
│ │      - Green line with squares (Pass)                │   │
│ │      - Red line with triangles (Fail)                │   │
│ │                                                       │   │
│ └──────────────────────────────────────────────────────┘   │
│                                                             │
│ #### Bein                                                   │
│ ┌──────────────────────────────────────────────────────┐   │
│ │                                                       │   │
│ │      [Bein Line Chart PNG Embedded Here]             │   │
│ │      - Blue line with circles (Total)                │   │
│ │      - Green line with squares (Pass)                │   │
│ │      - Red line with triangles (Fail)                │   │
│ │                                                       │   │
│ └──────────────────────────────────────────────────────┘   │
│                                                             │
│ #### Tataplay                                               │
│ ┌──────────────────────────────────────────────────────┐   │
│ │                                                       │   │
│ │      [Tataplay Line Chart PNG Embedded Here]         │   │
│ │      - Blue line with circles (Total)                │   │
│ │      - Green line with squares (Pass)                │   │
│ │      - Red line with triangles (Fail)                │   │
│ │                                                       │   │
│ └──────────────────────────────────────────────────────┘   │
└────────────────────────────────────────────────────────────┘
```

---

## Comparison: Before vs After

### BEFORE (Old Bar Chart):
```
┌──────────────────────────────────────────────────┐
│  All Projects Combined in ONE Chart              │
│  ┌──────────────────────────────────────────┐   │
│  │ [Consolidated Bar Chart]                 │   │
│  │ ████ Airtel-Target1                      │   │
│  │ ████ Airtel-Target2                      │   │
│  │ ████ Bein-Target1                        │   │
│  │ ████ Tataplay-Target1                    │   │
│  │ ... (many targets, cluttered)            │   │
│  └──────────────────────────────────────────┘   │
│  • Hard to read                                  │
│  • All projects mixed together                   │
│  • No trend visibility                           │
└──────────────────────────────────────────────────┘
```

### AFTER (New Line Charts):
```
┌──────────────────────────────────────────────────┐
│  Separate Charts Per Project                     │
│  ┌──────────────────────────────────────────┐   │
│  │ Airtel Chart (3 lines)                   │   │
│  │ ●───● Total                              │   │
│  │ ■───■ Pass                               │   │
│  │ ▲───▲ Fail                               │   │
│  └──────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────┐   │
│  │ Bein Chart (3 lines)                     │   │
│  │ ●───● Total                              │   │
│  │ ■───■ Pass                               │   │
│  │ ▲───▲ Fail                               │   │
│  └──────────────────────────────────────────┘   │
│  ┌──────────────────────────────────────────┐   │
│  │ Tataplay Chart (3 lines)                 │   │
│  │ ●───● Total                              │   │
│  │ ■───■ Pass                               │   │
│  │ ▲───▲ Fail                               │   │
│  └──────────────────────────────────────────┘   │
│  • Clean and focused                             │
│  • One chart per project                         │
│  • Trends visible over time                      │
└──────────────────────────────────────────────────┘
```

---

## Actual Chart Appearance (Generated by Matplotlib)

When the workflow runs, matplotlib will generate professional PNG images with:

1. **Chart Dimensions:** 14 inches wide × 8 inches tall (high resolution)
2. **Line Styles:**
   - Total: Blue (#1f77b4) solid line, circle markers (○)
   - Pass: Green (#28a745) solid line, square markers (□)
   - Fail: Red (#dc3545) solid line, triangle markers (△)
3. **Value Labels:** White text in colored boxes at each data point
4. **Grid:** Light gray dotted grid lines
5. **Legend:** Upper left corner with line descriptions
6. **Title:** Project name and "Target Summary (Total/Pass/Fail Trends)"
7. **Axes:**
   - X-axis: Dates in MM-DD format, rotated 45°
   - Y-axis: Test count with automatic scaling
8. **Footer:** Analysis period information

---

## Benefits of the New Visualization

✅ **Trend Analysis:** See how test counts change over time  
✅ **Project Focus:** Each project has dedicated chart  
✅ **Complete View:** See Total, Pass, AND Fail in one place  
✅ **Pattern Detection:** Easily spot spikes, drops, or trends  
✅ **Professional:** Clean matplotlib styling with proper formatting  
✅ **Consistent:** Matches other line charts in the report (Project Summary, Target Pass Count)

---

## Technical Details

**File Naming Pattern:**
```
target_summary_line_chart_20260110_Airtel.png
target_summary_line_chart_20260110_Bein.png
target_summary_line_chart_20260110_Tataplay.png
```

**Image Format:** PNG, 100 DPI, RGB color  
**Size:** ~50-100 KB per chart (depends on data points)  
**Embedded:** Base64-encoded in HTML email report

---

## When Will You See This?

The new line charts will appear in the next run of the `agent_release_tag_report` workflow after this PR is merged. Look for:

1. **Markdown Report:** L3 failure analysis markdown file
2. **HTML Report:** Consolidated HTML report in email
3. **Artifacts:** PNG files in workflow artifacts
4. **Section:** "Target Summary Line Charts" (search for 📊)

---

*Generated: 2026-01-10*  
*PR: Convert Target Summary from bar chart to line graphs*  
*Branch: copilot/fix-target-summary-graph*
