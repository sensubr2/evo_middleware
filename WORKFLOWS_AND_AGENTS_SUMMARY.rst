========================================
Workflows and Agents Summary
========================================

:Repository: synamedia-evo-sw/evo_middleware
:Generated: 2026-02-25
:Total Workflows: 48
:Total Agents: 12

This document provides a quick reference for all workflows and agents in the repository with their purposes and efficiency assessments.

.. contents:: Quick Navigation
   :depth: 3
   :local:

-----------

Part 1: Workflows (48)
======================

1. Test Workflows (L1-L4) - 26 Workflows
-----------------------------------------

L1 & L2 Unit/Component Tests (2 workflows)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - #
     - Workflow
     - Purpose
     - Efficiency
   * - 1
     - **L1.yml**
     - Unit tests with CMake build for middleware components
     - ⚠️ **Moderate** - 10-15 min builds, needs caching
   * - 2
     - **L2.yml**
     - Component integration tests with separate build dirs
     - ⚠️ **Moderate** - Complex per-component builds, verbose output

L3 Integration Tests (22 workflows)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - #
     - Workflow
     - Purpose
     - Efficiency
   * - 3
     - **L3_DailyRun.yml**
     - Daily orchestrator for all L3 integration tests
     - ✅ **Good** - Parallel execution, consolidated reporting
   * - 4
     - **L3_airtel.yml**
     - Airtel project test orchestrator
     - ✅ **Good** - Thin wrapper, calls L3_airtel_vstb
   * - 5
     - **L3_airtel_daily.yml**
     - Airtel daily integration testing
     - ⚠️ **Moderate** - 15-20 min, no build caching
   * - 6
     - **L3_airtel_vstb.yml**
     - Airtel vSTB PR validation tests
     - ⚠️ **Moderate** - 10-15 min, 3 retry logic
   * - 7
     - **L3_airtel_vstb_daily.yml**
     - Airtel vSTB daily scheduled tests
     - ⚠️ **Moderate** - Similar to PR, with DAILY_RUN params
   * - 8
     - **L3_bein.yml**
     - Bein project test orchestrator
     - ✅ **Good** - Thin wrapper
   * - 9
     - **L3_bein_daily.yml**
     - Bein daily integration testing
     - ⚠️ **Moderate** - 15-20 min runtime
   * - 10
     - **L3_bein_vstb.yml**
     - Bein vSTB integration tests
     - ⚠️ **Moderate** - Complex build patterns
   * - 11
     - **L3_bein_vstb_daily.yml**
     - Bein vSTB daily scheduled tests
     - ⚠️ **Moderate** - 15-20 min runtime
   * - 12
     - **L3_beinc.yml**
     - Bein-C variant orchestrator
     - ✅ **Good** - Orchestrator only
   * - 13
     - **L3_beinc_daily.yml**
     - Bein-C daily integration testing
     - ⚠️ **Moderate** - 15-20 min runtime
   * - 14
     - **L3_beinc_vstb.yml**
     - Bein-C vSTB integration tests
     - ⚠️ **Moderate** - Complex build patterns
   * - 15
     - **L3_beinc_vstb_daily.yml**
     - Bein-C vSTB daily scheduled tests
     - ⚠️ **Moderate** - 15-20 min runtime
   * - 16
     - **L3_tataplay.yml**
     - Tataplay orchestrator (vSTB + HW)
     - ✅ **Good** - Parallel vSTB and HW jobs
   * - 17
     - **L3_tataplay_daily.yml**
     - Tataplay daily integration testing
     - ⚠️ **Moderate** - 20-25 min runtime
   * - 18
     - **L3_tataplay_hw.yml**
     - Tataplay hardware testing on physical STBs
     - ⚠️ **Slow** - 15-30 min, hardware power cycling
   * - 19
     - **L3_tataplay_hw_daily.yml**
     - Tataplay HW daily scheduled tests
     - ⚠️ **Slow** - 25-30 min with STB operations
   * - 20
     - **L3_tataplay_vstb.yml**
     - Tataplay vSTB integration tests
     - ⚠️ **Moderate** - Complex build chains
   * - 21
     - **L3_tataplay_vstb_daily.yml**
     - Tataplay vSTB daily scheduled tests
     - ⚠️ **Moderate** - 20-25 min runtime
   * - 22
     - **Tataplay_LiveSuite.yml**
     - Tataplay live suite with stress configuration
     - ⚠️ **Moderate** - max-parallel: 5, 20+ min per target
   * - 23
     - **Draft_PR.yml**
     - Draft PR workflow (placeholder/test)
     - ✅ **Fast** - Minimal operations
   * - 24
     - **pull_request_workflow.yml**
     - PR validation orchestrator
     - ✅ **Good** - Coordinates multiple checks

L4 Stress/Soak Tests (5 workflows)
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - #
     - Workflow
     - Purpose
     - Efficiency
   * - 25
     - **L4_astro.yml**
     - Astro stress/soak testing
     - ⚠️ **Incomplete** - Placeholder
   * - 26
     - **L4_bein.yml**
     - Bein stress/soak testing
     - ⚠️ **Incomplete** - Placeholder
   * - 27
     - **L4_evoc.yml**
     - Evoc stress/soak testing
     - ⚠️ **Incomplete** - Placeholder
   * - 28
     - **L4_tataplay.yml**
     - Tataplay stress orchestrator
     - ✅ **Good** - Thin wrapper
   * - 29
     - **L4_tataplay_hw.yml**
     - Tataplay hardware stress testing
     - ⚠️ **Very Slow** - 30+ min by design (stress testing)

-----------

2. Agent Workflows - 7 Workflows
---------------------------------

.. list-table::
   :widths: 5 30 40 25
   :header-rows: 1

   * - #
     - Workflow
     - Purpose
     - Efficiency
   * - 30
     - **agent_release_tag_report.yml**
     - Daily orchestrator: release tag + all tests + consolidated report
     - ✅ **Excellent** - Well-architected pipeline with dependencies
   * - 31
     - **agent_create_release_tag.yml**
     - Creates daily release tags at 12:15 AM IST
     - ✅ **Excellent** - < 1 min, simple, idempotent
   * - 32
     - **agent_pr_analysis.yml**
     - Analyzes PRs by creator, type, area with graphs
     - ✅ **Good** - 5-10 min, weekly/monthly schedule
   * - 33
     - **agent_usage_tracking.yml**
     - Tracks agent usage in PRs with visualizations
     - ✅ **Good** - Similar to PR analysis, well-integrated
   * - 34
     - **agent_codeQL_alert.yml**
     - Nightly CodeQL security scanning
     - ⚠️ **Slow** - 20-30 min (build + scan), needs caching
   * - 35
     - **agent_doc_generation.yml**
     - Verifies PR documentation presence
     - ✅ **Good** - Quick validation, manual trigger
   * - 36
     - **agent_evpl3_reportcheck.yml**
     - L3 failure analysis with charts/reports
     - ✅ **Good** - 5-10 min, creates visualizations
   * - 37
     - **agent_iteration_tracking.yml**
     - Tracks GitHub Projects issues across iterations
     - ✅ **Good** - Manual only, snapshot/report modes

-----------

3. Quality & Security Workflows - 5 Workflows
----------------------------------------------

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - #
     - Workflow
     - Purpose
     - Efficiency
   * - 38
     - **pr_checks.yml**
     - PR orchestrator: template + YAML + Cppcheck
     - ✅ **Excellent** - Reusable workflow, parallel execution
   * - 39
     - **Cppcheck.yml**
     - Static analysis on changed C/C++ files only
     - ✅ **Good** - Changed files only, downloads tools on-demand
   * - 40
     - **codeql_scan.yml**
     - CodeQL security scan on PRs
     - ⚠️ **Slow** - 20-30 min build, skips drafts (good)
   * - 41
     - **mcp2_compliance.yml**
     - MCP2 compliance via external workflow
     - ✅ **Good** - Delegates to external system
   * - 42
     - **pr_template_check.yml**
     - Validates PR title format with regex
     - ✅ **Excellent** - < 1 min, simple check

-----------

4. Infrastructure Workflows - 10 Workflows
-------------------------------------------

.. list-table::
   :widths: 5 25 45 25
   :header-rows: 1

   * - #
     - Workflow
     - Purpose
     - Efficiency
   * - 43
     - **artifact_cleanup.yml**
     - Cleans up old workflow artifacts (retention)
     - ✅ **Good** - Scheduled cleanup, saves storage
   * - 44
     - **check_runner_cost.yml**
     - Monitors runner usage and costs
     - ✅ **Good** - Cost tracking, manual/scheduled
   * - 45
     - **check_runner_status.yml**
     - Checks self-hosted runner health/status
     - ✅ **Good** - Quick health checks
   * - 46
     - **workflow_cost_monitor.yml**
     - Analyzes workflow execution costs
     - ✅ **Good** - Cost analytics, scheduled
   * - 47
     - **workflow_yaml_validation.yml**
     - Validates workflow YAML syntax and structure
     - ✅ **Excellent** - Fast validation, catches errors early
   * - 48
     - **pr_merge_cancellation.yml**
     - Cancels running workflows on PR merge
     - ✅ **Good** - Prevents wasted resources

-----------

Workflow Efficiency Summary
----------------------------

**Overall Grade: B+ (Good with optimization opportunities)**

Strengths
~~~~~~~~~

- ✅ **100% self-hosted runners** = $0/month GitHub costs
- ✅ Smart PR change detection
- ✅ Well-structured orchestrators
- ✅ 73% use concurrency controls
- ✅ 46% reusable workflows

Top Optimization Opportunities
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

1. **Build Caching** (10-15 min savings) - L1/L2/L3/CodeQL rebuild from scratch
2. **vSTB Pool Warming** (6-8 min savings) - Reduce 480s wait to ~10s
3. **Shared CodeQL Artifacts** (10 min savings) - Eliminate duplicate builds
4. **Add Missing Timeouts** - 20 workflows lack timeout (risk mitigation)
5. **Pre-install Tools** (2-3 min savings) - Cppcheck downloads every run

**Estimated Savings: 20-30 minutes per workflow run**

===========

Part 2: Agents (12)
===================

1. Development Agents - 2 Agents
---------------------------------

code-writer-agent.md
~~~~~~~~~~~~~~~~~~~~

**Purpose:** End-to-end feature development orchestrator from requirements to production with comprehensive testing

**Efficiency:** ✅ **Excellent** - Optimized to 2,069 chars (72% reduction), implements L1 directly (~95%), clear delegation

**Key Capabilities:**

- Requirements analysis and clarification
- C/C++ code implementation with standards
- Direct L1 unit test creation
- Delegates L2/L3 to specialists
- Delegates complex design to code-designer
- CodeQL security integration
- CI/CD workflow integration

**When to Use:**

- Implementing complete features with tests
- Coordinating full development lifecycle
- Feature code with integrated testing
- L1 tests alongside code changes

**Character Count:** 2,069 / 30,000 (6.9%) ✅

code-designer-agent.md
~~~~~~~~~~~~~~~~~~~~~~

**Purpose:** Comprehensive design documentation with unified flow diagrams (component-wise and data flow)

**Efficiency:** ✅ **Excellent** - EPIC-based consolidation, clear workflow, JIRA ID derivation, unified design approach

**Key Capabilities:**

- Two-phase design flow (structural + operational)
- reStructuredText (.rst) formatting
- ASCII Art, PlantUML, Mermaid diagrams
- EPIC-based documentation (one .rst per EPIC)
- JIRA ID-based filename derivation
- Component architecture documentation
- Design review and quality standards

**When to Use:**

- Creating comprehensive architecture diagrams
- Design specifications before coding
- Documenting existing system design
- Complex features with >5 components
- EPIC-based multi-use-case documentation

**Character Count:** ~17,000 / 30,000 (56.7%) ✅

-----------

2. Test Writer Agents - 3 Agents
---------------------------------

l1-writer-agent.md
~~~~~~~~~~~~~~~~~~

**Purpose:** L1 unit test generation, documentation, and code review

**Efficiency:** ✅ **Good** - Specialized expert for complex L1 tests, standalone + delegation capable, used in ~5% of cases

**Key Capabilities:**

- Google Test (GTest) and Google Mock (GMock)
- Comprehensive test coverage (positive, negative, edge)
- Test organization and documentation
- Mocking and stubbing best practices
- reStructuredText (.rst) documentation
- Code review for L1 tests

**When to Use:**

- Dedicated L1 test creation for existing code
- Comprehensive L1 test review
- Batch creation of L1 tests for multiple modules
- Complex mocking requirements
- Expert-level L1 testing guidance

**Character Count:** ~15,000 / 30,000 (50.0%) ✅

l2-writer-agent.md
~~~~~~~~~~~~~~~~~~

**Purpose:** L2 component-level integration test development and documentation

**Efficiency:** ✅ **Good** - Component integration focus, real implementation approach, comprehensive build system knowledge

**Key Capabilities:**

- Component integration testing (API → implementation → backend)
- Real component implementation with minimal mocking
- Build configuration (src.mk, include.mk, CMakeLists.txt)
- L2 workflow integration
- reStructuredText (.rst) documentation
- Code review for L2 tests

**When to Use:**

- Creating L2 component-level tests
- L2 test documentation and build config
- Adding L2 tests to existing components
- End-to-end L2 development
- Component integration validation

**Character Count:** ~14,000 / 30,000 (46.7%) ✅

l3-writer-agent.md
~~~~~~~~~~~~~~~~~~

**Purpose:** End-to-end L3 integration test development, documentation, workflow analysis, and failure investigation

**Efficiency:** ✅ **Excellent** - Multi-capability (docs + analysis + review), workflow integration, failure classification

**Key Capabilities:**

- RST format documentation
- L3 test suite documentation structure
- GitHub Actions workflow analysis
- Failure classification (continuous vs intermittent)
- Project-based grouping (Tataplay, Bein, Airtel)
- Trend analysis and reporting
- Root cause investigation
- GitHub MCP server integration

**When to Use:**

- Creating/reviewing L3 test documentation
- Analyzing L3_DailyRun workflow failures
- Investigating L3 test failures with trends
- End-to-end L3 test development
- Integration test root cause analysis

**Character Count:** ~16,000 / 30,000 (53.3%) ✅

-----------

3. Analysis Agent - 1 Agent
----------------------------

code-analyser-agent.md
~~~~~~~~~~~~~~~~~~~~~~

**Purpose:** Crash analysis, defect detection, and log analysis

**Efficiency:** ✅ **Excellent** - Focus on analysis (not fixes), evidence-based, clear report formats, systematic methodology

**Key Capabilities:**

- Stack trace and crash dump analysis
- Memory leak and defect detection
- Log file parsing and pattern recognition
- Root cause analysis methodology
- CodeQL and Cppcheck integration
- Performance issue identification
- Systematic debugging approach

**When to Use:**

- Analyzing application crashes or core dumps
- Investigating memory leaks or resource issues
- Parsing log files for patterns
- Detecting code defects and vulnerabilities
- Troubleshooting intermittent failures
- Performance degradation analysis

**Character Count:** ~13,000 / 30,000 (43.3%) ✅

-----------

4. Infrastructure Agents - 2 Agents
------------------------------------

workflow-agent.md
~~~~~~~~~~~~~~~~~

**Purpose:** GitHub Actions workflow management, analysis, and optimization

**Efficiency:** ✅ **Excellent** - Critical rule enforcement (self-hosted only), cost optimization, GitHub MCP integration

**Key Capabilities:**

- Workflow design and creation
- Performance optimization
- Self-hosted runner management (EngIT, CICD)
- Error handling and reliability
- Security and secrets management
- CI/CD best practices
- GitHub MCP server integration

**When to Use:**

- Creating/modifying GitHub Actions workflows
- Optimizing workflow performance
- Analyzing workflow failures
- Enforcing self-hosted runner usage
- CI/CD troubleshooting

**Character Count:** ~12,000 / 30,000 (40.0%) ✅

agent-creator.md
~~~~~~~~~~~~~~~~

**Purpose:** Creating and maintaining GitHub Copilot agents with consistent standards

**Efficiency:** ✅ **Excellent** - Meta-agent, character limit enforcement (30K hard limit), systematic optimization

**Key Capabilities:**

- Agent structure and formatting standards
- Character limit management (30,000 hard limit)
- Target: 15,000-20,000 for maintainability
- Duplication detection and removal
- Content optimization techniques
- Agent integration documentation
- Quality assurance for agents

**When to Use:**

- Creating new custom agents
- Upgrading agents exceeding character limits
- Optimizing agents to remove duplication
- Ensuring consistent agent standards
- Agent documentation maintenance

**Character Count:** ~9,000 / 30,000 (30.0%) ✅

-----------

5. Supporting Agents - 4 Agents
--------------------------------

README.md
~~~~~~~~~

**Purpose:** Central hub documenting all custom agents with usage guidelines

**Content:**

- Complete agent catalog
- Usage examples and selection guidance
- Integration patterns
- Best practices
- Agent architecture overview
- Version history (v6.1)

**Efficiency:** ✅ **Excellent** - Comprehensive, well-organized, version tracking

build-config.md
~~~~~~~~~~~~~~~

**Purpose:** Build system configuration and standards

**Content:**

- Build system guidelines
- Makefile patterns
- CMakeLists.txt conventions
- Dependency management

**Efficiency:** ✅ **Good** - Focused build standards

doc-gen.md
~~~~~~~~~~

**Purpose:** Documentation generation standards and templates

**Content:**

- Documentation format standards
- RST syntax guidelines
- Documentation templates

**Efficiency:** ✅ **Good** - Clear documentation standards

style-guide.md
~~~~~~~~~~~~~~

**Purpose:** Code style and formatting standards

**Content:**

- C/C++ coding conventions
- Formatting rules
- Naming conventions

**Efficiency:** ✅ **Good** - Comprehensive style guide

-----------

Agent Efficiency Summary
-------------------------

**Overall Grade: A (Excellent)**

Strengths
~~~~~~~~~

- ✅ Clear purpose and scope for each agent
- ✅ Optimal character utilization (all within limits)
- ✅ Flexible usage (standalone + delegation)
- ✅ Comprehensive lifecycle coverage (L1/L2/L3)
- ✅ Strong separation of concerns
- ✅ Excellent documentation
- ✅ Recent optimization (v6.1)

Character Count Status
~~~~~~~~~~~~~~~~~~~~~~

- **Excellent (< 10%):** code-writer (6.9%)
- **Excellent (30%):** agent-creator (30%)
- **Good (40-50%):** workflow (40%), code-analyser (43.3%), l2-writer (46.7%), l1-writer (50%)
- **Good (50-60%):** l3-writer (53.3%), code-designer (56.7%)
- **All within 30,000 hard limit ✅**

Key Success Factors
~~~~~~~~~~~~~~~~~~~

1. Recent optimization - code-writer reduced 72%
2. Agent-creator for systematic maintenance
3. Clear delegation criteria
4. Comprehensive test coverage
5. Strong infrastructure support

===========

Comparison: Workflows vs Agents
================================

.. list-table::
   :widths: 30 35 35
   :header-rows: 1

   * - Aspect
     - Workflows (48)
     - Agents (12)
   * - **Grade**
     - B+ (Good)
     - A (Excellent)
   * - **Optimization State**
     - Needs improvement (caching, pool warming)
     - Well-optimized (v6.1 recent)
   * - **Cost**
     - $0/month (self-hosted) ✅
     - N/A (free)
   * - **Complexity**
     - High (hardware, build chains)
     - Moderate (clear patterns)
   * - **Maintenance**
     - 20+ similar L3 workflows
     - 12 distinct, minimal overlap
   * - **Maturity**
     - Solid foundation
     - Recently refined

**Key Insight:** Agents are more mature and optimized than workflows. Workflows have clear optimization opportunities while agents are already well-optimized with systematic maintenance.

===========

Overall Repository Assessment
==============================

Infrastructure Maturity: B+ to A
---------------------------------

Workflows: B+
~~~~~~~~~~~~~

- Solid foundation with clear optimization path
- Excellent cost management (100% self-hosted)
- Need: Build caching, vSTB pool warming, timeout controls
- Potential: 20-30 min savings per run

Agents: A
~~~~~~~~~

- Exceptionally well-designed
- Recently optimized (v6.1)
- Clear delegation patterns
- Systematic maintenance in place

Recommended Actions
-------------------

Workflows
~~~~~~~~~

1. Implement build artifact caching
2. Pre-warm vSTB pools
3. Add timeout controls to 20 workflows
4. Pre-install tools on runners

Agents
~~~~~~

1. Continue current approach (no changes needed)
2. Monitor character counts on updates
3. Track usage patterns
4. Apply agent-creator optimization as needed

===========

**For detailed analysis, see:**

- `WORKFLOW_ANALYSIS_COMPLETE.md <./WORKFLOW_ANALYSIS_COMPLETE.md>`_ - Comprehensive workflow analysis
- `AGENT_ANALYSIS_COMPLETE.md <./AGENT_ANALYSIS_COMPLETE.md>`_ - Comprehensive agent analysis

-----------

:Version: 1.0
:Last Updated: 2026-02-25
:Next Review: After major updates or every 6 months
