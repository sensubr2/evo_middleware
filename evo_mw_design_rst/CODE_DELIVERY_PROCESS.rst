===============================
DoD of evo_middleware
===============================

This document defines the Definition of Done (DOD) for evo_middleware- a comprehensive 7-phase agile lifecycle.

* **Requirements → Design → Security → Development → PR → Acceptance → Daily Run**

**Repository:** synamedia-evo-sw/evo_middleware (master/dev branches, 48 workflows, self-hosted runners)

✨ **Key Benefits**

* Agent-Driven Clarity: Every phase specifies which agent to use
* Security-First: Dedicated Phase 3 for security validation
* Enhanced Visualization: Flow diagram shows complete lifecycle
* Accurate Stats: 7 phases, 70+ activities, 8 agents

📊🤖  **DOD Lifecycle: Agent Integration (8 Specialized Agents)**

* Phase 1: Requirements & Planning
* Phase 2: Design & Architecture (code-designer-agent)
* Phase 3: Security (code-analyser-agent)
* Phase 4: Development (code-writer-agent, l1-writer-agent, l2-writer-agent, l3-writer-agent)
* Phase 5: PR Delivery (workflow-agent)
* Phase 6: Acceptance & Closure
* Phase 7: Daily Run & Regression Validation (workflow-agent, analyser-agents)

DOD Table
=========
.. raw:: html

   <table style="width: 100%; border-collapse: collapse; margin: 20px 0; border: 3px solid #333;">
     <thead>
       <tr style="background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);">
         <th colspan="4" style="padding: 15px; color: white; text-align: center; font-size: 18px; border: none;">
           DOD - Complete Agile Lifecycle (7 Phases)
         </th>
       </tr>
       <tr style="background-color: #f8f9fa;">
         <th style="padding: 12px; border: 2px solid #ddd; text-align: center; width: 10%; background-color: #FFF8DC;">
           <strong>Phase</strong>
         </th>
         <th style="padding: 12px; border: 2px solid #ddd; text-align: center; width: 35%; background-color: #e8f5e9;">
           <strong>Key Activities</strong>
         </th>
         <th style="padding: 12px; border: 2px solid #ddd; text-align: center; width: 25%; background-color: #FFE4B5;">
           <strong>Agent to Use</strong>
         </th>
         <th style="padding: 12px; border: 2px solid #ddd; text-align: center; width: 30%; background-color: #E0F2F1;">
           <strong>Success Criteria</strong>
         </th>
       </tr>
     </thead>
     <tbody>
       <!-- Phase 1: Requirements & Planning -->
       <tr>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; background-color: #FFF8DC;">
           <div style="background-color: #DAA520; color: white; padding: 8px; border-radius: 5px; text-align: center; font-weight: bold;">
             📋 Phase 1<br>Requirements & Planning
           </div>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Epic definition <br>
           ✓ Features breakdown with acceptance criteria<br>
           ✓ User stories creation ("As a...I want...so that...")<br>
           ✓ Story points estimation<br>
           ✓ Dependencies identification<br>
           ✓ Epic linked to JIRA<br>
           ✓ Features with acceptance criteria<br>
           ✓ User stories sized for sprint<br>
           ✓ Dependencies documented
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px; text-align: center;">
           <strong>General Purpose</strong><br>
           (Planning & Analysis)
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Epic linked to JIRA<br>
           ✓ Features defined<br>
           ✓ Stories sprint-ready<br>
           ✓ Dependencies tracked
         </td>
       </tr>
       
       <!-- Phase 2: Design & Architecture -->
       <tr>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; background-color: #E6E6FA;">
           <div style="background-color: #8B7EB8; color: white; padding: 8px; border-radius: 5px; text-align: center; font-weight: bold;">
             📐 Phase 2<br>Design & Architecture
           </div>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ HLD: Architecture diagrams, interfaces, data flow<br>
           ✓ LLD: Class design, algorithms, error handling<br>
           ✓ Design review <br>
           ✓ EPIC RST updare evo_mw_design_rst: design, L3, L4 case

         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px; text-align: center;">
           <strong>code-designer-agent</strong><br>
           (HLD/LLD Creation)
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ HLD complete<br>
           ✓ LLD approved<br>
           ✓ Design reviewed<br>
           ✓ RST documented
         </td>
       </tr>
       
       <!-- Phase 3: Security -->
       <tr>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; background-color: #90EE90;">
           <div style="background-color: #228B22; color: white; padding: 8px; border-radius: 5px; text-align: center; font-weight: bold;">
             🔍 Phase 3<br>Security
           </div>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Cppcheck static analysis<br>
           ✓ CodeQL security scan<br>
           ✓ Input validation implementation<br>
           ✓ Security vulnerabilities assessment<br>
           ✓ Thread safety for multi-threaded code<br>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px; text-align: center;">
           <strong>code-analyser-agent</strong><br>
           (Security Analysis)
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Cppcheck passes<br>
           ✓ CodeQL passes<br>
           ✓ No vulnerabilities<br>
           ✓ Thread-safe code
         </td>
       </tr>
       
       <!-- Phase 4: Development -->
       <tr>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; background-color: #ADD8E6;">
           <div style="background-color: #4682B4; color: white; padding: 8px; border-radius: 5px; text-align: center; font-weight: bold;">
             💻 Phase 4<br>Development
           </div>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 12px;">
           <strong>⭐ Code Implementation:</strong><br>
           ✓ Code implementation following guidelines<br>
           ✓ HLD/LLD upgrade and alignment<br>
           ✓ Memory safety & resource cleanup (RAII)<br>
           ✓ No compiler warnings<br>
           ✓ No memory leaks<br>
           ✓ Error handling & logging<br>
           ✓ Clear commit messages<br>
           <strong style="color: #d32f2f; margin-top: 8px; display: block;">⭐ Testing & Documentation :</strong><br>
           ✓ L1: Unit tests writing + L1 doc update<br>
           ✓ L2: Component tests writing+ L2 doc update<br>
           ✓ L3: Integration tests writing+ L3 doc update<br>
           ✓ L4: Fullstack tests (if perf-critical) + L4 doc update<br>
           ✓ EPIC RST upgrade wih PR in evo_mw_design_rst/<br>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px; text-align: center;">
           <strong>code-writer-agent</strong><br>
           (Implementation)<br><br>
           <strong>l1-writer-agent</strong><br>
           (L1 Tests + Docs)<br><br>
           <strong>l2-writer-agent</strong><br>
           (L2 Tests + Docs)<br><br>
           <strong>l3-writer-agent</strong><br>
           (L3 Tests + Docs)
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 12px;">
           ✓ Code complete<br>
           ✓ HLD/LLD updated<br>
           ✓ L1 tests + docs ✅<br>
           ✓ L2 tests + docs ✅<br>
           ✓ L3 tests + docs ✅<br>
           ✓ L4 (if required)<br>
           ✓ No regressions
         </td>
       </tr>
       
       <!-- Phase 5: PR Delivery -->
       <tr>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; background-color: #F0E68C;">
           <div style="background-color: #BDB76B; color: white; padding: 8px; border-radius: 5px; text-align: center; font-weight: bold;">
             📤 Phase 5<br>PR Delivery
           </div>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 12px;">
           <strong>Pull Request, Code Review & Quality Gates:</strong><br>
           ✓ PR created with proper title/description<br>
           ✓ PR linked to JIRA story<br>
           ✓ Self-review by author<br>
           ✓ All comments addressed<br>
           ✓ 2+ approvals obtained<br>
           ✓ Code complexity acceptable<br>
           ✓ Cppcheck validation passes<br>
           ✓ L1, L2, L3, L4 workflows pass<br>
           ✓ YAML validation passes<br>
           ✓ All mandatory checks pass<br>
           ✓ Merge completed successfully<br>
           ✓ Feature PR merge to master
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px; text-align: center;">
           <strong>workflow-agent</strong><br>
           (CI/CD Management)
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 12px;">
           ✓ 2+ approvals<br>
           ✓ All workflows pass<br>
           ✓ PR merged<br>
         </td>
       </tr>
       
       <!-- Phase 6: Acceptance & Closure -->
       <tr>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; background-color: #98FB98;">
           <div style="background-color: #3CB371; color: white; padding: 8px; border-radius: 5px; text-align: center; font-weight: bold;">
             🎯 Phase 6<br>Acceptance & Closure
           </div>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Acceptance criteria validation<br>
           ✓ Product Owner acceptance obtained<br>
           ✓ JIRA story marked "Done"<br>
           ✓ Demo prepared for sprint review<br>
           ✓ Release notes prepared<br>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px; text-align: center;">
           <strong>General Purpose</strong><br>
           (Review & Closure)
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Criteria met<br>
           ✓ PO accepted<br>
           ✓ JIRA updated<br>
           ✓ Release notes ready
         </td>
       </tr>
       
       <!-- Phase 7: Daily Run & Regression Validation -->
       <tr>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; background-color: #FFE4E1;">
           <div style="background-color: #CD5C5C; color: white; padding: 8px; border-radius: 5px; text-align: center; font-weight: bold;">
             📊 Phase 7<br>Daily Run & Regression Validation
           </div>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Daily run validation for regression detection<br>
           ✓ PR analysis and impact assessment<br>
           ✓ L1 tests daily execution<br>
           ✓ L2 tests daily execution<br>
           ✓ L3 tests daily execution<br>
           ✓ L3 trend analysis and reporting<br>
           ✓ L4 tests execution<br>
           ✓ L4 trend analysis and reporting<br>
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px; text-align: center;">
           <strong>workflow-agent</strong><br>
           (Daily Validation)<br><br>
           <strong>code-analyser-agent</strong><br>
           (Regression Analysis)
         </td>
         <td style="padding: 12px; border: 2px solid #ddd; vertical-align: top; font-size: 13px;">
           ✓ Daily runs pass<br>
           ✓ L1, L2, L3,L4 daily ✅<br>
           ✓ L3 trend tracked<br>
           ✓ L4 trend tracked<br>
           ✓ No regressions
         </td>
       </tr>
       
       <!-- Success Banner -->
       <tr>
         <td colspan="4" style="padding: 15px; border: 2px solid #ddd; background-color: #f1f8e9; text-align: center;">
           <div style="display: inline-block; background-color: #689F38; color: white; padding: 12px 25px; border-radius: 25px; font-size: 16px; font-weight: bold;">
             ✅ FEATURE COMPLETE & DEPLOYED
           </div>
         </td>
       </tr>
     </tbody>
   </table>

   <div style="margin: 20px 0; padding: 15px; background-color: #fff9c4; border-left: 5px solid #FBC02D; border-radius: 3px;">
     <strong>📌 Key Points About This DOD:</strong>
     <ul style="margin: 10px 0; padding-left: 20px;">
       <li><strong>Complete Lifecycle (7 Phases):</strong> Comprehensive DOD from Requirements (Phase 1) to Daily Run Validation (Phase 7)</li>
       <li><strong>Agent-Driven Development:</strong> Each phase specifies which agent developers should use for optimal efficiency</li>
       <li><strong>Phase 1:</strong> Foundation with Requirements & Planning </li>
       <li><strong>Phase 2:</strong> Design & Architecture (using code-designer-agent)</li>
       <li><strong>Phase 3:</strong> Security-first approach with thread safety validation (using code-analyser-agent)</li>
       <li><strong>Phase 4:</strong> Development with HLD/LLD upgrade, integrated testing + documentation (using code-writer-agent, l1/l2/l3-writer-agents)</li>
       <li><strong>Phase 5:</strong> PR Delivery with comprehensive CI/CD validation and merge (using workflow-agent)</li>
       <li><strong>Phase 6:</strong> Acceptance validation and closure with PO sign-off</li>
       <li><strong>Phase 7:</strong> Continuous validation with daily runs, trend analysis, and regression detection (using workflow-agent, code-analyser-agent)</li>
       <li><strong>Mandatory Testing:</strong> L1, L2, L3 tests with documentation are mandatory; L4 required for performance-critical features</li>
       <li><strong>Agent Integration:</strong> Specialized agents streamline each phase ensuring consistency and quality</li>
     </ul>
   </div>


Flow
----

.. code-block:: text

    DOD 7-Phase Lifecycle - Each Phase as Separate Component
    
    ═══════════════════════════════════════════════════════════════════════════════════════
    Layer 1: Planning & Architecture
    ═══════════════════════════════════════════════════════════════════════════════════════
    
    ┌─────────────────────────────┐             ┌─────────────────────────────┐
    │  PHASE 1                    │             │  PHASE 2                    │
    │  Requirements & Planning    │────────────▶│  Design & Architecture      │
    │                             │             │                             │
    │  • Epic definition          │             │  • HLD creation             │
    │  • User stories             │             │  • LLD development          │
    │  • Acceptance criteria      │             │  • Design review            │
    │  • Story points             │             │  • Tech stack selection     │
    │                             │             │                             │
    │  Agent: General Purpose     │             │  Agent: code-designer-agent │
    └─────────────────────────────┘             └─────────────────────────────┘
                                                             │
                                                             ▼
    ═══════════════════════════════════════════════════════════════════════════════════════
    Layer 2: Security & Development
    ═══════════════════════════════════════════════════════════════════════════════════════
    
    ┌─────────────────────────────┐             ┌─────────────────────────────┐
    │  PHASE 3                    │             │  PHASE 4                    │
    │  Security                   │────────────▶│  Development                │
    │                             │             │                             │
    │  • Cppcheck analysis        │             │  • Code implementation      │
    │  • CodeQL scan              │             │  • L1 tests + docs          │
    │  • Input validation         │             │  • L2 tests + docs          │
    │  • Thread safety            │             │  • L3 tests + docs          │
    │  • OWASP practices          │             │  • HLD/LLD upgrade          │
    │                             │             │                             │
    │  Agent: code-analyser-agent │             │  Agents: code-writer-agent  │
    │                             │             │          l1-writer-agent    │
    │                             │             │          l2-writer-agent    │
    │                             │             │          l3-writer-agent    │
    └─────────────────────────────┘             └─────────────────────────────┘
                                                             │
                                                             ▼
    ═══════════════════════════════════════════════════════════════════════════════════════
    Layer 3: Delivery & Acceptance
    ═══════════════════════════════════════════════════════════════════════════════════════
    
    ┌─────────────────────────────┐             ┌─────────────────────────────┐
    │  PHASE 5                    │             │  PHASE 6                    │
    │  PR Delivery                │────────────▶│  Acceptance & Closure       │
    │                             │             │                             │
    │  • PR creation              │             │  • Acceptance criteria      │
    │  • Self-review              │             │  • PO acceptance            │
    │  • Peer review              │             │  • JIRA closure             │
    │  • L1/L2/L3/L4 tests        │             │  • Sprint demo              │
    │  • Cppcheck                 │             │  • Release notes            │
    │  • CodeQL                   │             │                             │
    │  • Merge                    │             │  Agent: General Purpose     │
    │                             │             │                             │
    │  Agent: workflow-agent      │             │                             │
    └─────────────────────────────┘             └─────────────────────────────┘
                                                             │
                                                             ▼
    ═══════════════════════════════════════════════════════════════════════════════════════
    Layer 4: Continuous Validation
    ═══════════════════════════════════════════════════════════════════════════════════════
    
    ┌─────────────────────────────────────────────────────────────────┐
    │  PHASE 7                                                        │
    │  Daily Run & Regression Testing                                 │
    │                                                                 │
    │  • L1/L2/L3 daily execution                                     │
    │  • L4 fullstack tests                                         │
    │  • Trend analysis                                               │
    │  • PR impact assessment                                         │
    │  • Regression detection                                         │
    │                                                                 │
    │  Agents: workflow-agent, code-analyser-agent                    │
    └─────────────────────────────────────────────────────────────────┘


Sequential Process Details
===========================

Phase 1: Requirements & Planning
---------------------------------

Epic definition with business value and features breakdown. Create user stories with acceptance criteria ("As a...I want...so that...").
Estimate story points and identify dependencies. Link epic to JIRA and ensure stories are sized for sprint.

**Agent:** Use General Purpose agent for planning and analysis work.

Phase 2: Design & Architecture  
------------------------------

Create HLD with architecture diagrams, interfaces, and data flow. Develop LLD with class design, algorithms, and error handling.
Conduct design review with architect and select technology stack. Store design documentation in evo_mw_design_rst/ as RST files.

**Agent:** Use **code-designer-agent** for HLD/LLD creation and documentation.

Phase 3: Security
-----------------

Run Cppcheck static analysis and CodeQL security scan. Implement input validation and follow OWASP secure coding practices.
Assess security vulnerabilities and ensure thread safety for multi-threaded code.

**Agent:** Use **code-analyser-agent** for security analysis and thread safety validation.

Phase 4: Development
--------------------

Implement code following guidelines with HLD/LLD upgrade and alignment. Ensure memory safety with RAII, no compiler warnings, and branch up-to-date.
**L1, L2, L3 test creation with documentation is MANDATORY** for any feature delivery. These tests must be included in the PR.

- **L1:** Unit tests + L1 doc update
- **L2:** Component tests + L2 doc update  
- **L3:** Integration tests + L3 doc update
- **L4:** Full stack tests + L4 doc update

Update HLD/LLD documentation, API docs, and README/user guides.

**Agents:**
- **code-writer-agent** for implementation
- **l1-writer-agent** for L1 tests + docs
- **l2-writer-agent** for L2 tests + docs
- **l3-writer-agent** for L3 tests + docs

Phase 5: PR Delivery
--------------------

Create PR from feature branch with proper title format ([JIRA-ID] or type:). Complete self-review and obtain peer review by 2+ team members.
Automated workflows validate PR title, YAML syntax, run Cppcheck, CodeQL, and execute L1, L2, L3, L4 tests across all platforms (tataplay, bein, astro, evoc).

Address all review comments and ensure quality gates pass. Once all checks pass and approvals obtained, merge PR to master/dev.

**Agent:** Use **workflow-agent** for CI/CD management and workflow orchestration.

Phase 6: Acceptance & Closure
-----------------------------

Validate acceptance criteria and obtain Product Owner acceptance. Mark JIRA story as "Done" and prepare demo for sprint review.
Document lessons learned and prepare release notes with rollback plan if high-risk.

**Agent:** Use General Purpose agent for review and closure activities.

Phase 7: Daily Run & Regression Validation
------------------------------------------

Post-merge daily run (Agent evo_mw release) validates integration nightly. Execute L1, L2, L3 tests daily with trend analysis and reporting.
Run L4 fullstack tests with trend monitoring. Perform PR analysis and impact assessment to detect regressions.

**Agents:**
- **workflow-agent** for daily validation orchestration
- **code-analyser-agent** for regression analysis and trend monitoring

.. raw:: html
References and Additional Resources
====================================
Appendix A: Workflow Summary Table
===================================

.. list-table:: Complete Workflow List
   :widths: 5 25 30 20 20
   :header-rows: 1

   * - #
     - Workflow
     - Purpose
     - Execution Time
     - Trigger
   * - 1
     - pull_request_workflow.yml
     - PR orchestrator and validation
     - 40-60 min
     - PR event
   * - 2
     - pr_template_check.yml
     - Validate PR title format
     - < 1 min
     - PR event
   * - 3
     - workflow_yaml_validation.yml
     - Validate YAML syntax
     - < 1 min
     - PR event
   * - 4
     - Cppcheck.yml
     - Static code analysis
     - 5-10 min
     - PR event
   * - 5
     - codeql_scan.yml
     - Security vulnerability scan
     - 20-30 min
     - PR event
   * - 6
     - L1.yml
     - Unit tests
     - 10-15 min
     - PR event
   * - 7
     - L2.yml
     - Component tests
     - 15-20 min
     - PR event
   * - 8
     - L3_tataplay.yml
     - Tataplay integration
     - 20-25 min
     - PR event
   * - 9
     - L3_bein.yml
     - Bein integration
     - 15-20 min
     - PR event
   * - 10
     - L3_airtel.yml
     - Airtel integration
     - 15-20 min
     - PR event
   * - 10a
     - L4_tataplay.yml
     - Tataplay fullstack tests
     - 30-60 min
     - PR event
   * - 10b
     - L4_bein.yml
     - Bein fullstack tests
     - 30-60 min
     - PR event
   * - 10c
     - L4_astro.yml
     - Astro fullstack tests
     - 30-60 min
     - PR event
   * - 10d
     - L4_evoc.yml
     - EvoC fullstack tests
     - 30-60 min
     - PR event
   * - 11
     - agent_release_tag_report.yml
     - Daily release orchestrator (includes L3 tests)
     - 60-90 min
     - Daily 12:30 AM IST
   * - 12
     - agent_create_release_tag.yml
     - Create daily release tag
     - < 1 min
     - Daily 12:15 AM IST
   * - 13
     - agent_evpl3_reportcheck.yml
     - L3 failure analysis (integrated in release orchestrator)
     - 5-10 min
     - Part of daily run
   * - 14
     - agent_pr_analysis.yml
     - PR metrics and trends
     - 5-10 min
     - Weekly
   * - 16
     - agent_usage_tracking.yml
     - Agent usage tracking
     - 5-10 min
     - Weekly

Appendix B: Test Level Comparison
==================================

.. list-table:: Test Level Characteristics
   :widths: 15 20 20 20 25
   :header-rows: 1

   * - Test Level
     - Scope
     - Time
     - Failures
     - Fix Complexity
   * - **L1**
     - Function/Unit
     - 10-15 min
     - Rare (>99% pass)
     - Low
   * - **L2**
     - Component
     - 15-20 min
     - Occasional (>98% pass)
     - Medium
   * - **L3**
     - Integration
     - 15-25 min
     - Common (>95% pass)
     - High
   * - **L4**
     - Fullstack
     - 30+ min
     - Expected (>90% pass)
     - Very High

Appendix D: Key File Locations
===============================

**Workflow Files:**

* ``.github/workflows/`` - All GitHub Actions workflows

**Test Files:**

* ``evo_tools/L1Tests/`` - L1 unit tests
* ``evo_tools/L2Tests/`` - L2 component tests
* ``evo_tools/droid/`` - L3 integration test infrastructure

**Design Documentation:**

* ``evo_mw_design_rst/`` - Design RST files (CODE_DELIVERY_PROCESS.rst, EPIC-SAMPLE.rst, etc.)
* ``evo_tools/L1Tests/docs/`` - L1 unit test documentation
* ``evo_tools/L2Tests/docs/`` - L2 component test documentation
* ``evo_tools/droid/docs/`` - L3 integration test documentation

**Scripts:**

* ``.github/scripts/`` - Workflow helper scripts

**Shared Storage:**

* ``/auto/spvss-evo-astro/IB_CI/RUNNER_JOBS/`` - NFS test artifacts and results

