# DocAgent Report

**Analysis Period:** 2025-11-08 08:00 PM IST to 2025-11-15 08:00 PM IST

**Total PRs Merged:** 24

---

## Summary by Category

- **Source Changes:** 5 PRs
- **L1 Changes:** 1 PRs
- **L3 Changes:** 6 PRs
- **YML Changes:** 10 PRs
- **Doc Updates:** 2 PRs

---

## Source Changes

### PR #904: test: Fixed the Astro V2 Droid build Failure

**Merged by:** @Thirunavukkarasi

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/904

**Files Changed:** 6

<details>
<summary>View changed files</summary>

- `cmaf/logging_service/src/ConvivaLoggingProxy.cpp`
- `cmaf/logging_service/src/ConvivaLoggingProxy.h`
- `cmaf/logging_service/src/ConvivaPlatformIntegration.cpp`
- `cmaf/logging_service/src/IVPALoggingProxy.cpp`
- `cmaf/logging_service/src/IVPALoggingProxy.h`
- `network/UPNP_EVO/libupnp/Makefile`

</details>

---

### PR #898: test: Fixed the pipeline issues

**Merged by:** @Thirunavukkarasi

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/898

**Files Changed:** 2

<details>
<summary>View changed files</summary>

- `helper/HOTPLUG_HELPER/inc/nds`
- `network/mhc_http_wrapper/src/lib/upset/src/makefile`

</details>

---

### PR #897: feat: Gerrit and github sync

**Merged by:** @Thirunavukkarasi

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/897

**Files Changed:** 1000

<details>
<summary>View changed files</summary>

- `cmaf/logging_service/third_party/conviva/README.md`
- `security/VGV/inc/Readme.txt`
- `Iris/iris-wrapper-evo/projects/iris_defines.mk`
- `cmaf/logging_service/src/ConvivaLoggingProxy.cpp`
- `cmaf/logging_service/src/ConvivaLoggingProxy.h`
- `cmaf/logging_service/src/ConvivaPlatformIntegration.cpp`
- `cmaf/logging_service/src/ConvivaPlatformIntegration.h`
- `cmaf/logging_service/src/IVPALoggingProxy.cpp`
- `cmaf/logging_service/src/IVPALoggingProxy.h`
- `cmaf/logging_service/src/LoggingService.cpp`
- `cmaf/logging_service/src/LoggingService.h`
- `cmaf/logging_service/third_party/conviva/CHANGES`
- `cmaf/logging_service/third_party/conviva/README`
- `cmaf/logging_service/third_party/conviva/make.conf`
- `cmaf/logging_service/third_party/conviva/makefile`

*...and 985 more files*

</details>

---

### PR #882: test: Consolidate L3 test summaries with Failure Details in L3_DailyRun, create L4 project hierarchy

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/882

**Files Changed:** 17

<details>
<summary>View changed files</summary>

- `evo_tools/droid/framework/TestHarnessController.java`
- `.github/workflows/L3_airtel_vstb.yml`
- `.github/workflows/L3_airtel_vstb_daily.yml`
- `.github/workflows/L3_bein_vstb.yml`
- `.github/workflows/L3_bein_vstb_daily.yml`
- `.github/workflows/L3_beinc_vstb.yml`
- `.github/workflows/L3_beinc_vstb_daily.yml`
- `.github/workflows/L3_tataplay_vstb.yml`
- `.github/workflows/L3_tataplay_vstb_daily.yml`
- `.github/workflows/L4.yml`
- `.github/workflows/L4_EvoC_hw.yml`
- `.github/workflows/L4_evoc.yml`
- `.github/workflows/L4_tataplay.yml`
- `.github/workflows/L4_tataplay_hw.yml`
- `.github/workflows/pull_request_workflow.yml`

*...and 2 more files*

</details>

**Documentation Status:** ⚠️ Issues Found

- PR has L3 test changes but NO documentation updates

---

### PR #886: test: Fixed the Build issue on the UPNP component

**Merged by:** @Thirunavukkarasi

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/886

**Files Changed:** 4

<details>
<summary>View changed files</summary>

- `network/UPNP/src/common/src/makefile`
- `network/UPNP/src/libraries.mk`
- `network/UPNP/src/makefile`
- `network/UPNP/src/upnp/src/makefile`

</details>

---

## L1 Changes

### PR #895: test: Fix issues identified in L3 failure analysis report

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/895

**Files Changed:** 4

<details>
<summary>View changed files</summary>

- `evo_tools/L1Tests/tests/AppEngine/commercialiconTest.cpp`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/S17_T1_AspectRatio.java`
- `.github/scripts/analyze_l3_workflow_failures.py`
- `.github/scripts/consolidate_reports.py`

</details>

**Documentation Status:** ⚠️ Issues Found

- PR has L1 test changes but NO documentation updates
- PR has L3 test changes but NO documentation updates

---

## L3 Changes

### PR #878: test: New testcase to validate Addition Max Favourite and Deletion

**Merged by:** @Prathyushakothuru

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/878

**Files Changed:** 4

<details>
<summary>View changed files</summary>

- `evo_tools/droid/application/java/bin/asset/config/TestRuns/favouriteService.xml`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/favouriteService/S15_T10_Max_FavouriteService.java`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/favouriteService/docs/S15_T10_Max_FavouriteService.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/favouriteService/docs/S15_T10_Max_FavouriteService.rst`

</details>

**Documentation Status:** ⚠️ Issues Found

- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/favouriteService/docs/S15_T10_Max_FavouriteService.html: Documentation lacks proper structure (headings/sections)

---

### PR #896: test: Addition of new QRCode suite test

**Merged by:** @veekshagokul

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/896

**Files Changed:** 8

<details>
<summary>View changed files</summary>

- `evo_tools/droid/application/java/bin/asset/config/TestRuns/QRCode.xml`
- `evo_tools/droid/application/java/build/Master_RUN_LINK.xml`
- `evo_tools/droid/application/java/build/build.xml`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/QRCode/QRCodeSuite.java`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/QRCode/S23_T1_QRCode.java`
- `evo_tools/droid/application/native/makefile`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/QRCode/docs/qrcode.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/QRCode/docs/qrcode.rst`

</details>

**Documentation Status:** ⚠️ Issues Found

- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/QRCode/docs/qrcode.html: Documentation lacks proper structure (headings/sections)

---

### PR #899: test: Fix L3 test reporting missing matrix job results and ensure consistency across PR and Daily workflows

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/899

**Files Changed:** 7

<details>
<summary>View changed files</summary>

- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/ChannelZapping/S0_T4_SDHDHEVCZap.java`
- `.github/workflows/L3_DailyRun.yml`
- `.github/workflows/L3_airtel_vstb.yml`
- `.github/workflows/L3_bein_vstb.yml`
- `.github/workflows/L3_beinc_vstb.yml`
- `.github/workflows/L3_tataplay_hw.yml`
- `.github/workflows/L3_tataplay_vstb.yml`

</details>

**Documentation Status:** ⚠️ Issues Found

- PR has L3 test changes but NO documentation updates

---

### PR #839: test: EVP L3: Added L3 test for HD/Resolution Settings

**Merged by:** @Sheetal401

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/839

**Files Changed:** 12

<details>
<summary>View changed files</summary>

- `evo_tools/droid/application/java/bin/asset/config/TestRuns/Settings.xml`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/S21_T6_HDPortSettingsTest.java`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_LanguageSetting.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_LanguageSetting.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_PictureSettings.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_PictureSettings.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T4_BannerSettingsTest.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T4_BannerSettingsTest.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T5_ReminderPopUpSettingsTest.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T5_ReminderPopUpSettingsTest.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/Settings_Tests.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/Settings_Tests.rst`

</details>

**Documentation Status:** ⚠️ Issues Found

- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_LanguageSetting.html: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_LanguageSetting.html
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_LanguageSetting.rst: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_LanguageSetting.rst
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_PictureSettings.html: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_PictureSettings.html
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_PictureSettings.rst: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T2_PictureSettings.rst
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T4_BannerSettingsTest.html: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T4_BannerSettingsTest.html
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T4_BannerSettingsTest.rst: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T4_BannerSettingsTest.rst
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T5_ReminderPopUpSettingsTest.html: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T5_ReminderPopUpSettingsTest.html
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T5_ReminderPopUpSettingsTest.rst: File not found: evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/S21_T5_ReminderPopUpSettingsTest.rst
- L3 doc format issue in evo_tools/droid/application/java/src/com/nds/droid/app/testcases/Settings/docs/Settings_Tests.html: Documentation lacks proper structure (headings/sections)

---

### PR #861: test: [L3] Standardize AspectRatio documentation to match StandBy format

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/861

**Files Changed:** 9

<details>
<summary>View changed files</summary>

- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/AspectRatioSuite.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/AspectRatioSuite.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/S17_T1_AspectRatio.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/S17_T1_AspectRatio.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/S17_T2_AspectRatio.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/S17_T2_AspectRatio.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/S17_T3_AspectRatio.html`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/S17_T3_AspectRatio.rst`
- `evo_tools/droid/application/java/src/com/nds/droid/app/testcases/AspectRatio/docs/index.rst`

</details>

---

### PR #879: [STBSW-170] [FDITWSTB-170] Initial Check-In of L3 Droid for Bharti Homecast HD PVR for VSTB

**Merged by:** @SKrishnaKishore

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/879

**Files Changed:** 10

<details>
<summary>View changed files</summary>

- `evo_tools/droid/application/java/config/BhartiPVR/biphb1/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biphb1/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biphb1_evo12/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biphb1_evo12/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biphb1_v/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biphub1/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biphub1/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biptb1/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/biptb1/droid.cfg`
- `evo_tools/droid/application/java/config/BhartiPVR/common_v/droid.cfg`

</details>

**Documentation Status:** ⚠️ Issues Found

- PR has L3 test changes but NO documentation updates

---

## YML Changes

### PR #927: test: Fix deprecated actions/upload-artifact in agent_doc_generation workflow

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/927

**Files Changed:** 1

<details>
<summary>View changed files</summary>

- `.github/workflows/agent_doc_generation.yml`

</details>

---

### PR #926: feat: Add PR analysis workflow with creator type and file change categorization, and schedule nightly agent workflows

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/926

**Files Changed:** 13

<details>
<summary>View changed files</summary>

- `.github/workflows/agent_codeQL_alert.yml`
- `.github/workflows/agent_doc_generation.yml`
- `.github/workflows/agent_evpl3_reportcheck.yml`
- `.github/workflows/agent_pr_analysis.yml`
- `.github/NIGHTLY_CODEQL_SUMMARY.md`
- `.github/README_NIGHTLY_ANALYSIS.md`
- `.github/README_NIGHTLY_CODEQL.md`
- `.github/pr_analysis/QUICKSTART.md`
- `.github/pr_analysis/README.md`
- `.github/scripts/README_PR_ANALYSIS.md`
- `.github/pr_analysis/.gitignore`
- `.github/scripts/agent_pr_analysis.py`
- `.github/scripts/analyze_merged_prs.py`

</details>

---

### PR #925: feat: Align nightly CodeQL queries with agent mode configuration, rename workflow files, and enhance reporting

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/925

**Files Changed:** 12

<details>
<summary>View changed files</summary>

- `.github/workflows/agent_codeQL_alert.yml`
- `.github/workflows/agent_evpl3_reportcheck.yml`
- `.github/workflows/agent_overnight_doc_generation.yml`
- `.github/workflows/copilot_night_codeQL.yml`
- `.github/NIGHTLY_CODEQL_SUMMARY.md`
- `.github/QUICK_REFERENCE_NIGHTLY_CODEQL.md`
- `.github/README_NIGHTLY_ANALYSIS.md`
- `.github/README_NIGHTLY_CODEQL.md`
- `.github/README_WORKFLOW_ANALYSIS.md`
- `.github/agents/coding-agent.md`
- `.github/scripts/QUICKSTART.md`
- `.github/scripts/README_L3_FAILURE_ANALYSIS.md`

</details>

---

### PR #924: feat: CodeQL workflow skipped on manual trigger with no recent code changes

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/924

**Files Changed:** 1

<details>
<summary>View changed files</summary>

- `.github/workflows/copilot_night_codeQL.yml`

</details>

---

### PR #923: test: Add .yml extension to CodeQL workflow file

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/923

**Files Changed:** 4

<details>
<summary>View changed files</summary>

- `.github/workflows/copilot_night_codeQL.yml`
- `.github/NIGHTLY_CODEQL_SUMMARY.md`
- `.github/QUICK_REFERENCE_NIGHTLY_CODEQL.md`
- `.github/README_NIGHTLY_CODEQL.md`

</details>

---

### PR #919: feat: Add nightly CodeQL security analysis with intelligent source code filtering

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/919

**Files Changed:** 4

<details>
<summary>View changed files</summary>

- `.github/workflows/nightly_codeql.yml`
- `.github/NIGHTLY_CODEQL_SUMMARY.md`
- `.github/QUICK_REFERENCE_NIGHTLY_CODEQL.md`
- `.github/README_NIGHTLY_CODEQL.md`

</details>

---

### PR #918: test: Rename workflow to PR AutoDraft

**Merged by:** @latramia

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/918

**Files Changed:** 1

<details>
<summary>View changed files</summary>

- `.github/workflows/Draft_PR.yml`

</details>

---

### PR #913: feat: Add Copilot doc agent for L1/L3 test documentation verification with grouped PR reporting

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/913

**Files Changed:** 9

<details>
<summary>View changed files</summary>

- `.github/workflows/nightly_pr_analysis.yml`
- `.github/QUICKSTART_NIGHTLY_ANALYSIS.md`
- `.github/README_NIGHTLY_ANALYSIS.md`
- `.github/nightly_analysis/EXAMPLE_L1_CHANGELOG.md`
- `.github/nightly_analysis/EXAMPLE_SOURCE_CHANGELOG.md`
- `.github/nightly_analysis/EXAMPLE_analysis_2025-11-14.md`
- `.github/nightly_analysis/README.md`
- `README.md`
- `.github/scripts/analyze_merged_prs.py`

</details>

---

### PR #907: test: Fix permission denied errors in L3 workflow cleanup steps and add pass-through logic

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/907

**Files Changed:** 11

<details>
<summary>View changed files</summary>

- `.github/workflows/L3_airtel_vstb.yml`
- `.github/workflows/L3_airtel_vstb_daily.yml`
- `.github/workflows/L3_bein_vstb.yml`
- `.github/workflows/L3_bein_vstb_daily.yml`
- `.github/workflows/L3_beinc_vstb.yml`
- `.github/workflows/L3_beinc_vstb_daily.yml`
- `.github/workflows/L3_tataplay_hw.yml`
- `.github/workflows/L3_tataplay_hw_daily.yml`
- `.github/workflows/L3_tataplay_vstb.yml`
- `.github/workflows/L3_tataplay_vstb_daily.yml`
- `.github/workflows/pull_request_workflow.yml`

</details>

---

### PR #900: test: Upgrade upload-artifact action to version 4

**Merged by:** @Thirunavukkarasi

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/900

**Files Changed:** 2

<details>
<summary>View changed files</summary>

- `.github/workflows/l3_failure_analysis.yml`
- `.github/scripts/analyze_l3_workflow_failures.py`

</details>

---

## Doc Updates

### PR #920: feat: Rename nightly_codeql.yml to copilot_night_codeQL

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/920

**Files Changed:** 4

<details>
<summary>View changed files</summary>

- `.github/NIGHTLY_CODEQL_SUMMARY.md`
- `.github/QUICK_REFERENCE_NIGHTLY_CODEQL.md`
- `.github/README_NIGHTLY_CODEQL.md`
- `.github/workflows/copilot_night_codeQL`

</details>

---

### PR #901: test: Add test-level failure analysis and Project vs Target structure to L3 failure reports

**Merged by:** @Copilot

**Link:** https://github.com/synamedia-evo-sw/evo_middleware/pull/901

**Files Changed:** 2

<details>
<summary>View changed files</summary>

- `.github/scripts/README_L3_FAILURE_ANALYSIS.md`
- `.github/scripts/analyze_l3_workflow_failures.py`

</details>

---

