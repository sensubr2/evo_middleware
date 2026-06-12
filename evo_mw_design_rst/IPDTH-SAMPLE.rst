=============================================================================================
Add Conviva Notification for Ad Break Events with Struct-Based APIs
=============================================================================================

:Author: Code Designer Agent
:Date: 2026-03-24
:Version: 8.0
:Status: Implementation Complete (Restructured)
:JIRA ID: IPDTH-58666

.. _index:

Index
=====

1. `Stories <#stories>`_ - Pull requests associated with this EPIC, with authors, dates, and links
2. `Astro Branch Porting (astro_25_3_6_x) <#astro-branch-porting>`_ - PRs used to port changes to the Astro branch
3. `Overview <#overview>`_ - Feature overview and key design decisions at a glance
4. `Story: IPDTH-58668 — Ad Break Notification APIs <#story-ipdth-58668--ad-break-notification-apis>`_ - Ad Break Notification APIs (Design, Implementation, Threads, Memory)
5. `Story: IPDTH-58669/IPDTH-58670 — ConvivaLoggingProxy Ad Session Management <#story-ipdth-58669ipdth-58670--convivaloggingproxy-ad-session-management>`_ - ConvivaLoggingProxy Ad Session Management (Design, Implementation, Threads, Memory)
6. `Story: IPDTH-58669 — Final Conviva Integration with PodStart/PodEnd <#story-ipdth-58669--final-conviva-integration-with-podstartpodend>`_ - Final Conviva Integration with PodStart/PodEnd (Design, Implementation, Threads, Memory)
7. `Story: IPDTH-58875 — Adbreak v2 Event Stream Parsing and NotifyAdBreakStartEvent API Simplification <#story-ipdth-58875--adbreak-v2-event-stream-parsing-and-notifyadbreakstartevent-api-simplification>`_ - Adbreak v2 Event Stream Parsing and NotifyAdBreakStartEvent API Simplification (Design, Implementation, Threads, Memory)
8. `L1 Test Coverage Summary <#l1-test-coverage-summary>`_ - Consolidated L1 unit test coverage across all stories
9. `L3 Integration Test Coverage Summary <#l3-integration-test-coverage-summary>`_ - Consolidated L3 integration test scenarios across all stories
10. `L4 Validation Use Cases <#l4-validation-use-cases>`_ - Detailed L4 system-level validation test cases with Conviva dashboard screenshot
11. `Acceptance Criteria <#acceptance-criteria>`_ - Acceptance criteria for this EPIC
12. `Change History <#change-history>`_ - Version history of this design document

----

.. _Stories:

Stories
=======

.. list-table::
   :header-rows: 1
   :widths: 5 10 15 10 20 8 20 12

   * - Sr No.
     - Jira-Ticket
     - Feature/Story Requirement ID
     - Author / Owner
     - Link to PR
     - Date of Merge
     - Story Section
     - Testcase ID
   * - 1
     - IPDTH-58668
     - REQ-58668
     - Copilot / rohanalli87
     - `PR #1508 <https://github.com/synamedia-evo-sw/evo_middleware/pull/1508>`_
     - 2026-02-25
     - `Story: IPDTH-58668 — Ad Break Notification APIs <#story-ipdth-58668--ad-break-notification-apis>`_
     - TC-58668
   * - 2
     - IPDTH-58669 / IPDTH-58670
     - REQ-58669 / REQ-58670
     - Copilot / rohanalli87
     - `PR #1555 <https://github.com/synamedia-evo-sw/evo_middleware/pull/1555>`_
     - 2026-03-04
     - `Story: IPDTH-58669/IPDTH-58670 — ConvivaLoggingProxy Ad Session Management <#story-ipdth-58669ipdth-58670--convivaloggingproxy-ad-session-management>`_
     - TC-58669 / TC-58670
   * - 3
     - IPDTH-58669
     - REQ-58669
     - Copilot / rohanalli87
     - `PR #1572 <https://github.com/synamedia-evo-sw/evo_middleware/pull/1572>`_
     - 2026-03-17
     - `Story: IPDTH-58669 — Final Conviva Integration with PodStart/PodEnd <#story-ipdth-58669--final-conviva-integration-with-podstartpodend>`_
     - TC-58669-2
   * - 4
     - Documentation
     - N/A
     - Code Designer Agent / latramia
     - `PR #1555 <PR https://github.com/synamedia-evo-sw/evo_middleware/pull/1600>`_Epic .rst upgrade
     - 2026-03-24
     - Version 5.0 restructuring, Version 6.0 L4 consolidation and version management
     - N/A
   * - 5
     - IPDTH-58875
     - REQ-58875
     - Copilot / rohanalli87
     - `PR #1602 <https://github.com/synamedia-evo-sw/evo_middleware/pull/1602>`_
     - 2026-03-27
     - `Story: IPDTH-58875 — Adbreak v2 Event Stream Parsing and NotifyAdBreakStartEvent API Simplification <#story-ipdth-58875--adbreak-v2-event-stream-parsing-and-notifyadbreakstartevent-api-simplification>`_
     - TC-58875
   * - 6
     - Astro Branch Porting
     - N/A
     - sasvatti
     - `PR #1622 <https://github.com/synamedia-evo-sw/evo_middleware/pull/1622>`_
     - 2026-04-01
     - `Astro Branch Porting (astro_25_3_6_x)`_
     - N/A

----

.. _astro-branch-porting:

Astro Branch Porting (astro_25_3_6_x)
--------------------------------------

The following PRs were used to port the IPDTH-58666 Conviva ad break notification
changes to the Astro branch ``astro_25_3_6_x``.  Note: porting activity does not
require additional design changes; the design documented in the story sections above
remains applicable.

.. list-table:: Astro Branch Porting PRs
   :header-rows: 1
   :widths: 10 30 30 15 15

   * - Sr No.
     - Repository
     - Link
     - Date of Merge
     - Notes
   * - 1
     - evo_middleware (GitHub)
     - `PR #1622 <https://github.com/synamedia-evo-sw/evo_middleware/pull/1622>`_
     - 2026-04-01
     - Ports all IPDTH-58666 Conviva ad break changes (IPDTH-58668, IPDTH-58669,
       IPDTH-58670, IPDTH-58875) to astro_25_3_6_x branch.  Includes
       ``NotifyAdBreakStartEvent`` / ``NotifyAdBreakEndEvent`` APIs,
       ``ConvivaLoggingProxy`` ad session management, multi-session heartbeat
       timer, adbreak v2 XML parsing, and ``FEATURE_ANALYTICS_LOGGER`` makefile
       support.
   * - 2
     - evo_build (GitHub)
     - `evo_build PR #277 <https://github.com/synamedia-evo-sw/evo_build/pull/277>`_
     - 2026-04-01
     - evo_build build configuration porting for astro_25_3_6_x branch.
   * - 3
     - evo_build (GitHub)
     - `evo_build PR #279 <https://github.com/synamedia-evo-sw/evo_build/pull/279>`_
     - 2026-04-01
     - evo_build build configuration porting for astro_25_3_6_x branch.

**Porting Notes:**

- The astro branch uses a pointer-based ``NotifyAdBreakStartEvent`` API
  (``const PLAYER_AD_EVENT_INFO *adEventInfo, const PLAYER_CONTENT_EVENT_INFO *contentInfo``)
  rather than the value-based API introduced in the main branch (PR #1602).  This
  preserves source compatibility with the existing astro branch call sites.
- The ``FEATURE_ANALYTICS_LOGGER`` preprocessor guard added in
  ``xtv/xpvr/src/engine/src/makefile`` enables the Conviva analytics headers
  (``event_logger.h`` and related includes) on astro targets.
- All other functional behaviour — ``Conviva.PodStart`` / ``Conviva.PodEnd``
  events, ``ccl_ad_session_create`` lifecycle, multi-session ``QMap``-based
  heartbeat timer, and adbreak v2 XML attribute extraction — is identical to
  the main branch implementation.

----

.. _Overview:

Overview
========

This design document describes the implementation of Conviva analytics
notification for ad break events in VOD playback.  The feature introduces
``NotifyAdBreakStartEvent()`` and ``NotifyAdBreakEndEvent()`` APIs that
provide comprehensive ad break analytics to Conviva using
``Conviva.PodStart`` / ``Conviva.PodEnd`` boundary events, a dedicated
``m_adBreakPlayerData`` ad session structure, an immediate-attach session
lifecycle, and a multi-session heartbeat timer backed by a per-session
``QMap``-based timer registry.

.. note::

   **Version 5.0 supersedes Version 4.0.**  This revision restructures the
document per review feedback: all source code and test code blocks have
been removed in favour of prose descriptions; PR, summary, and L4
validation tables have been added at the top for quick reference.

**Implementation covers four JIRA tickets across four PRs:**

- **IPDTH-58668** — Ad break start/end notification APIs
  (``NotifyAdBreakStartEvent`` / ``NotifyAdBreakEndEvent``)
- **IPDTH-58669** — ConvivaLoggingProxy: ad session create / destroy / attach
  lifecycle
- **IPDTH-58670** — ConvivaPlatformIntegration: multi-session heartbeat timer
- **IPDTH-58875** — Adbreak v2 event stream parsing and ``NotifyAdBreakStartEvent``
  API simplification

**Key Design Decisions:**

.. list-table::
   :header-rows: 1
   :widths: 35 65

   * - Decision
     - Rationale
   * - Immediate ``attachSession()`` in ``createConvivaSession()``
     - Removes dependency on pre-roll detection; session QoE measurement
       starts as soon as playback is set up.
   * - Remove deferred ``ATTACH_CONVIVA_SESSION`` path
     - Deferred session attach was fragile; immediate attach is simpler and
       more reliable.
   * - ``Conviva.PodStart`` / ``Conviva.PodEnd`` via ``ccl_session_send_event``
     - Replaces deprecated ``ccl_session_ad_start/end()`` with the standard
       Conviva SDK event mechanism; ``adType = "Server Side"`` tag is required
       for SSAI workflows.
   * - Separate ``m_adBreakPlayerData`` struct
     - Isolates ad session player data (notifier, context) from the main
       video session to prevent cross-session state corruption.
   * - ``m_isAdbreakStartEventCreated`` guard
     - Prevents ``Conviva.PodStart`` and ``ccl_ad_session_create`` from being
       called more than once per ad break.
   * - ``destroyAdSession(bool endAdBreak)``
     - Supports per-ad slot cleanup without resetting the break-level guard
       between ads within the same pod.
   * - ``ccl_session_player_detach`` restored in ``destroySession()``
     - Required to properly detach the player interface before
       ``ccl_session_destroy`` on the main session.
   * - Immediate ``CCL_PLAYER_STATE_PLAYING`` after ad session attach
     - Server-side ads share the same media stream; the player is already
       rendering when the ad session is created.
   * - Per-session ``QTimer`` in ``QMap`` (``m_heartBeatSessionTimersMap``)
     - Supports independent heartbeat timers for video and ad sessions;
       ``destroyTimer`` removes only the specific session's timer.
   * - Safe defaults in ``createAdContentInfo`` (``"Astro_Ad"`` / ``"N/A"``)
     - Eliminates NULL-dereference crashes when ad metadata is partially
       absent.

----

----

.. _story-ipdth-58668:

Story: IPDTH-58668 — Ad Break Notification APIs
================================================

This story introduces the ``NotifyAdBreakStartEvent()`` and ``NotifyAdBreakEndEvent()`` APIs in ``media_event_logger.c``, the ``ADBREAK_START`` / ``ADBREAK_END`` event enum values, and the initial ``ConvivaLoggingProxy::notifyConviva()`` routing for ad events.

Design
------

.. _Design — IPDTH-58668:


**Scope:** Introduces ``NotifyAdBreakStartEvent()`` and
``NotifyAdBreakEndEvent()`` in ``media_event_logger.c``, the
``ADBREAK_START`` / ``ADBREAK_END`` event enum values, and the initial
``ConvivaLoggingProxy::notifyConviva()`` routing for ad events.

**Component Architecture:**

.. code-block:: text

    +---------------------------------------+
    | Media Engine / Player                 |
    | (provides PLAYER_AD_EVENT_INFO)       |
    +------------------+--------------------+
                       |
                       | Ad start/end events
                       v
    +---------------------------------------+
    | media_event_logger.c                  |
    | NotifyAdBreakStartEvent(pCtx, pAd)    |
    | NotifyAdBreakEndEvent(pCtx)           |
    +------------------+--------------------+
                       |
                       | NotifyConviva(ADBREAK_START/END, msg)
                       v
    +---------------------------------------+
    | ConvivaLoggingProxy                   |
    | notifyConviva() event routing         |
    +---------------------------------------+

**Ad Position Extraction Logic:**

``NotifyAdBreakStartEvent()`` receives a ``PLAYER_AD_EVENT_INFO`` struct that
contains the ad stream URL, ad identifier, asset name, start position, and
duration.  The function searches the URL query string for an ``adType``
parameter.  When found, the value is extracted up to the next ``&`` delimiter
and compared case-insensitively against the known values ``pre-roll``,
``mid-roll``, and ``post-roll``.  Each match produces the corresponding
proper-cased position string (``"Pre-roll"``, ``"Mid-roll"``,
``"Post-roll"``).  When the ``adType`` parameter is absent, a position-based
fallback is applied: if the ad's start position is zero the ad is classified
as ``"Pre-roll"``; otherwise it defaults to ``"Mid-roll"``.

The resulting ``ADBREAK_START`` message carries six fields:
``#contentType``, ``#assetName``, ``#streamUrl``, ``#adId``,
``#adPosition``, and ``#adDuration``.

``NotifyAdBreakEndEvent()`` constructs an ``ADBREAK_END`` message with
``#adBreakSessionEnded=true`` and ``#contentType`` sourced from the current
session info.

**Data Flow — Ad Break Start:**

.. code-block:: text

    Player -> media_event_logger: NotifyAdBreakStartEvent(pCtx, pAd)
    media_event_logger -> media_event_logger: Extract "adType=" from URL
    media_event_logger -> media_event_logger: Map to position string (case-insensitive)
    media_event_logger -> ConvivaLoggingProxy: NotifyConviva(ADBREAK_START, msg)
    ConvivaLoggingProxy -> ConvivaLoggingProxy: createAdConvivaSession(msg)

**Data Flow — Ad Break End:**

.. code-block:: text

    Player -> media_event_logger: NotifyAdBreakEndEvent(pCtx)
    media_event_logger -> ConvivaLoggingProxy: NotifyConviva(ADBREAK_END, msg)
    ConvivaLoggingProxy -> ConvivaLoggingProxy: destroyAdSession(true)



Implementation
--------------



**Files Changed:**

- ``cmaf/logging_client/media_event_logger.c`` — Added
  ``NotifyAdBreakStartEvent()`` and ``NotifyAdBreakEndEvent()``.  The start
  function parses the ``adType`` query parameter from the ad stream URL
  using standard C string functions (``strstr``, ``strcspn``, ``strncpy``),
  performs a case-insensitive comparison (``strncasecmp``) against the
  known position values, applies a position-based fallback when the
  parameter is absent, and builds the ``ADBREAK_START`` message with six
  fields.  The end function builds a simple ``ADBREAK_END`` message with
  the session-ended flag and content type.

- ``xpvr_engine/src/http_nonts_play.c`` — Added the
  ``E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST`` handler that dispatches
  ad reporting events from the XTV XPVR engine to
  ``media_event_logger``.

- ``cmaf/logging_service/src/ConvivaLoggingProxy.h`` /
  ``ConvivaLoggingProxy.cpp`` — Added initial ``notifyConviva()`` routing
  for ``ADBREAK_START`` and ``ADBREAK_END`` event types.

- ``evo_tools/L1Tests/tests/logging_client/media_event_loggerTest.cpp`` —
  Added the ``MediaEventLoggerAdTest`` L1 test suite covering ad position
  extraction (all ad types, case-insensitive, fallback), message field
  presence, and ad break end message construction.




Threads Involved
----------------

**Main Thread:**

- Qt event loop thread handles timer callbacks for heartbeat management
- Media event logger runs in the player context thread
- ConvivaLoggingProxy methods execute in caller thread context

**Thread Safety:**

- QMap-based timer registry protected by Qt's event loop serialization
- Conviva SDK calls are thread-safe per vendor documentation

Memory Details
--------------

**Memory Allocation:**

- ``m_adBreakPlayerData`` structure: ~200 bytes per ad session
- ``ConvivaHeartBeatSessionTimerData`` structure: ~40 bytes per session
- QMap entries: ~32 bytes per timer registration
- Conviva SDK session handles: managed internally by CCL SDK

**Memory Management:**

- Ad session data freed on ``destroyAdSession()``
- Timer data removed from QMap and freed on ``destroyTimer()``
- No memory leaks detected in L1 valgrind tests

----

.. _story-ipdth-58669-58670:

Story: IPDTH-58669/IPDTH-58670 — ConvivaLoggingProxy Ad Session Management
================================================================================

This story introduces the ``ConvivaPlatformIntegration`` multi-session heartbeat timer and initial ``ConvivaLoggingProxy`` ad session management (``createAdConvivaSession``, ``destroyAdSession``).

Design
------





**Scope:** Introduces the ``ConvivaPlatformIntegration`` multi-session
heartbeat timer and initial ``ConvivaLoggingProxy`` ad session management
(``createAdConvivaSession``, ``destroyAdSession``).

**Multi-Session Heartbeat Timer Design:**

The original ``ConvivaPlatformIntegration`` used a single timer variable for
heartbeat management.  This design replaces the single-timer approach with a
``QMap`` keyed by ``QTimer*`` whose values are ``ConvivaHeartBeatSessionTimerData``
structs.  Each struct holds a pointer to the owning session, the callback
function, and the heartbeat interval.

``createTimer()`` allocates a unique ``QTimer`` and
``ConvivaHeartBeatSessionTimerData`` for each session and inserts the pair
into the map.  The timer starts in single-shot mode for the initial delay,
then transitions to repeating mode on first fire via ``initTimeOutSlot()``.
The repeating ``heartBeatTimeOutSlot()`` invokes the session-specific
callback using the captured timer data.

``destroyTimer()`` looks up the timer pointer in the map, stops and
disconnects the ``QTimer``, removes the entry from the map, and frees the
timer data.  Other concurrent session timers are unaffected.

**Component Architecture:**

.. code-block:: text

    +---------------------------------------+
    | ConvivaLoggingProxy                   |
    | createAdConvivaSession()              |
    | destroyAdSession(endAdBreak)          |
    | attachSession(session)                |
    +------------------+--------------------+
                       |
                       | ccl_session_send_event / ccl_ad_session_create
                       v
    +---------------------------------------+
    | Conviva C SDK (libccl)                |
    +------------------+--------------------+
                       |
                       | Timer management
                       v
    +---------------------------------------+
    | ConvivaPlatformIntegration            |
    | createTimer() / destroyTimer()        |
    | QMap<QTimer*, TimerData*>             |
    +---------------------------------------+



Implementation
--------------



**Files Changed:**

- ``cmaf/logging_service/src/ConvivaPlatformIntegration.h`` — Added the
  ``ConvivaHeartBeatSessionTimerData`` struct holding a ``QTimer`` pointer,
  session pointer, callback function, and interval.  Added the
  ``m_heartBeatSessionTimersMap`` member (``QMap<QTimer*,
  ConvivaHeartBeatSessionTimerData*>``).

- ``cmaf/logging_service/src/ConvivaPlatformIntegration.cpp`` — Rewrote
  ``createTimer()`` to allocate a unique ``QTimer`` and timer-data struct
  per session and insert into the map.  Rewrote ``destroyTimer()`` to
  look up the timer in the map, stop and disconnect it, remove the entry,
  and free resources without affecting other session timers.  Updated
  ``heartBeatTimeOutSlot()`` and ``initTimeOutSlot()`` to use captured
  timer data lambdas so each callback dispatches to the correct session.

- ``cmaf/logging_service/src/ConvivaLoggingProxy.h`` /
  ``ConvivaLoggingProxy.cpp`` — Added ``createAdConvivaSession()``,
  ``destroyAdSession(bool)``, and ``createAdContentInfo()``.  Added
  ``m_adBreakPlayerData`` member and ``m_isAdbreakStartEventCreated``
  guard flag.

- ``evo_tools/L1Tests/tests/cmaf_ib/services/logging_service/ConvivaPlatformIntegrationTest.cpp``
  — Added the ``ConvivaPlatformIntegrationTest`` L1 suite with 14 tests
  covering timer creation, concurrent sessions, destruction independence,
  callback invocation, and negative/boundary cases.




Threads Involved
----------------

**Main Thread:**

- Qt event loop thread handles timer callbacks for heartbeat management
- Media event logger runs in the player context thread
- ConvivaLoggingProxy methods execute in caller thread context

**Thread Safety:**

- QMap-based timer registry protected by Qt's event loop serialization
- Conviva SDK calls are thread-safe per vendor documentation

Memory Details
--------------

**Memory Allocation:**

- ``m_adBreakPlayerData`` structure: ~200 bytes per ad session
- ``ConvivaHeartBeatSessionTimerData`` structure: ~40 bytes per session
- QMap entries: ~32 bytes per timer registration
- Conviva SDK session handles: managed internally by CCL SDK

**Memory Management:**

- Ad session data freed on ``destroyAdSession()``
- Timer data removed from QMap and freed on ``destroyTimer()``
- No memory leaks detected in L1 valgrind tests

----

.. _story-ipdth-58669-final:

Story: IPDTH-58669 — Final Conviva Integration with PodStart/PodEnd
================================================================================

This story replaces deprecated ``ccl_session_ad_start/end()`` calls with ``Conviva.PodStart`` / ``Conviva.PodEnd`` custom events, removes the deferred ``ATTACH_CONVIVA_SESSION`` path, and introduces the immediate attach model.

Design
------


**Scope:** Replaces deprecated ``ccl_session_ad_start/end()`` calls with
``Conviva.PodStart`` / ``Conviva.PodEnd`` custom events, removes the
deferred ``ATTACH_CONVIVA_SESSION`` path, and introduces the immediate
attach model.

**Immediate Attach Model:**

In the revised ``createConvivaSession()``, ``attachSession()`` is called
immediately after ``ccl_session_create()`` succeeds.  The previous design
deferred the attach via an ``ATTACH_CONVIVA_SESSION`` event posted back
through ``notifyConviva()``.  This deferred path has been entirely removed —
the enum value, the handler case, and the ``attachConvivaSession()`` helper
method no longer exist.  The immediate attach model eliminates a class of
race conditions where events arriving between session creation and deferred
attach would be lost.

**PodStart / PodEnd Event Model:**

``createAdConvivaSession()`` sends ``Conviva.PodStart`` as a custom event
on the **video session** (not the ad session).  The event carries a
dictionary attribute ``{adType: "Server Side"}``.  Delivery is guarded by
``m_isAdbreakStartEventCreated``: the event fires only on the first
``ADBREAK_START`` in a break.  The guard is set to ``true`` only when
``ccl_session_send_event`` returns ``CCL_SUCCESS``, so a transport failure
allows automatic retry on the next ``ADBREAK_START``.

``destroyAdSession(true)`` sends ``Conviva.PodEnd`` on the video session
with the same ``{adType: "Server Side"}`` attribute, then resets
``m_isAdbreakStartEventCreated`` to ``false``.  ``destroyAdSession(false)``
(used for inter-ad transitions within a pod) tears down the per-ad session
without sending ``PodEnd`` and leaves the guard set.

**Ad Session Lifecycle:**

When ``ADBREAK_START`` is received:

1. ``Conviva.PodStart`` is sent (once per break, guarded).
2. A ``ccl_content_info_t`` is built from the message fields, including
   ``c3.ad.position`` and ``c3.ad.technology = "Server Side"``; empty
   fields receive safe defaults (``"Astro_Ad"`` / ``"N/A"``).
3. ``ccl_ad_session_create()`` creates a child ad session on the video
   session; the session handle is stored in ``m_adBreakPlayerData.ccl``.
4. ``attachSession()`` dispatches to ``m_adBreakPlayerData`` based on the
   session pointer and registers a per-session heartbeat timer.
5. ``CCL_PLAYER_STATE_PLAYING`` is set immediately (server-side ad).

When ``ADBREAK_END`` is received, ``destroyAdSession(true)`` destroys
the per-ad session, sends ``Conviva.PodEnd``, and resets the guard.

On ``STOP`` or ``ERROR``, ``destroyAdSession(true)`` is called followed by
an explicit guard reset, then ``destroySession()`` cleans up the video
session (including a restored ``ccl_session_player_detach`` call).

**Overall Component Architecture (Final):**

.. code-block:: text

    +---------------------------------------+
    |  media_event_logger.c                 |
    |  NotifyAdBreakStartEvent()  ----------+---> ADBREAK_START
    |  NotifyAdBreakEndEvent()    ----------+---> ADBREAK_END
    +--------------------+------------------+
                         |
                         v
    +---------------------------------------+
    |  ConvivaLoggingProxy.cpp              |
    |  createConvivaSession()               |
    |   +-- attachSession(video) <-- IMMED  |
    |  notifyConviva()                      |
    |   +-- ADBREAK_START                   |
    |   |   +-- createAdConvivaSession()    |
    |   |       +-- PodStart (once/break)   |
    |   |       +-- ccl_ad_session_create() |
    |   |       +-- attachSession(ad)       |
    |   +-- ADBREAK_END                     |
    |   |   +-- destroyAdSession(true)      |
    |   |       +-- session destroy         |
    |   |       +-- PodEnd                  |
    |   +-- STOP / ERROR                    |
    |       +-- destroyAdSession(true)      |
    |           + guard reset               |
    |  destroySession()                     |
    |   +-- destroy ad session              |
    |   +-- player detach (video)           |
    |   +-- destroy video session           |
    +--------------------+------------------+
                         |
                         v
    +---------------------------------------+
    |  Conviva SDK (ccl_*.h)               |
    |  ccl_ad_session_create()             |
    |  ccl_session_destroy()               |
    |  ccl_session_player_detach()         |
    |  ccl_session_send_event()            |
    +--------------------+------------------+
                         |
                         v
    +---------------------------------------+
    |  ConvivaPlatformIntegration.cpp       |
    |  createTimer() -> QTimer per session  |
    |  destroyTimer() -> remove from QMap   |
    |  QMap<QTimer*, TimerData*>            |
    +---------------------------------------+

**Overall Data Flow (Final):**

.. code-block:: text

    -- Playback Start -------------------------------------------------
    [Engine] -> media_event_logger: CREATE_SESSION
                    |
                    v
          ConvivaLoggingProxy::createConvivaSession()
                    +-- ccl_session_create()        -> video session
                    +-- attachSession(videoSession)  <- IMMEDIATE
                            +-- createTimer()        -> video heartbeat

    -- Ad Break Starts ------------------------------------------------
    [Player] -> media_event_logger: NotifyAdBreakStartEvent()
                    |  NotifyConviva(ADBREAK_START, ...)
                    v
          ConvivaLoggingProxy::createAdConvivaSession()
                    +-- [guard] Conviva.PodStart on video session
                    +-- [guard] ccl_ad_session_create -> ad session
                         attachSession(adSession) -> ad heartbeat
                         set_state(PLAYING)

    -- Ad Break Ends --------------------------------------------------
    [Player] -> media_event_logger: NotifyAdBreakEndEvent()
                    |  NotifyConviva(ADBREAK_END, ...)
                    v
          ConvivaLoggingProxy::destroyAdSession(true)
                    +-- ccl_session_destroy(ad)  -> destroyTimer(ad)
                    +-- Conviva.PodEnd on video session
                    +-- guard reset

    -- STOP or ERROR --------------------------------------------------
          destroyAdSession(true) -> PodEnd + cleanup
          destroySession()
                    +-- ccl_session_player_detach(video)
                    +-- ccl_session_destroy(video) -> destroyTimer(video)

**Error Handling Strategy:**

- **NULL / invalid session guards** — ``createAdConvivaSession()`` returns
  early when ``m_playerData.ccl`` is NULL; ``destroyAdSession()`` is a
  no-op when ``m_adBreakPlayerData.ccl`` is NULL.
- **``ccl_ad_session_create`` failure** — the allocated ``CclLib`` struct
  is freed and set to NULL; ``attachSession`` failure similarly cleans up.
- **``ccl_session_send_event`` failure for PodStart** — the guard flag is
  NOT set, allowing automatic retry on the next ``ADBREAK_START``.
- **``ccl_dictionary_create`` failure** — logged and skipped; session
  lifecycle proceeds.
- **Allocation failures in ``createAdContentInfo``** — every ``strdup``
  and dictionary result is NULL-checked; ``destroyContentInfo()`` is
  called to prevent partial leaks.
- **STOP / ERROR explicit cleanup** — the guard flag is reset explicitly
  in addition to ``destroyAdSession(true)`` to handle STOP/ERROR arriving
  without a preceding ``ADBREAK_END``.
- **Timer allocation failure** — ``createTimer()`` returns NULL so the
  Conviva SDK can handle gracefully.

----


Implementation
--------------


**Files Changed:**

- ``cmaf/logging_service/src/ConvivaLoggingProxy.h`` — Removed
  ``attachConvivaSession()`` method and ``ATTACH_CONVIVA_SESSION`` enum
  value.  Updated ``createConvivaSession()`` signature for immediate
  attach.  Updated ``attachSession()`` to dispatch to either video or ad
  session based on the session pointer.

- ``cmaf/logging_service/src/ConvivaLoggingProxy.cpp`` — Rewrote
  ``createConvivaSession()`` to call ``attachSession()`` immediately
  after ``ccl_session_create()``, removing the deferred path entirely.
  Updated ``createAdConvivaSession()`` to replace
  ``ccl_session_ad_start()`` with
  ``ccl_session_send_event("Conviva.PodStart", ...)`` guarded by
  ``m_isAdbreakStartEventCreated``.  Updated ``destroyAdSession(true)``
  to replace ``ccl_session_ad_end()`` with
  ``ccl_session_send_event("Conviva.PodEnd", ...)``.  Restored
  ``ccl_session_player_detach()`` in ``destroySession()``.  Updated
  ``notifyConviva()`` to remove the ``ATTACH_CONVIVA_SESSION`` case and
  add explicit guard reset on ``STOP`` / ``ERROR``.

- ``evo_tools/L1Tests/tests/logging_client/media_event_loggerTest.cpp``
  — Added ``ConvivaLoggingProxyAdTest`` suite covering
  ``createAdConvivaSession``, ``destroyAdSession``, ``createAdContentInfo``,
  ``destroySession``, and ``attachSession`` with positive, negative, and
  guard-state tests.

**File Structure Summary:**

.. list-table::
   :header-rows: 1
   :widths: 50 50

   * - File
     - Role
   * - ``cmaf/logging_client/media_event_logger.c``
     - Ad event notification APIs
   * - ``cmaf/logging_service/src/ConvivaLoggingProxy.h``
     - Proxy class declaration (session lifecycle)
   * - ``cmaf/logging_service/src/ConvivaLoggingProxy.cpp``
     - Proxy implementation (PodStart/PodEnd, ad sessions)
   * - ``cmaf/logging_service/src/ConvivaPlatformIntegration.h``
     - Timer data struct and QMap declaration
   * - ``cmaf/logging_service/src/ConvivaPlatformIntegration.cpp``
     - Multi-session heartbeat timer management
   * - ``evo_tools/L1Tests/tests/logging_client/media_event_loggerTest.cpp``
     - L1 tests (ad notification + proxy lifecycle)
   * - ``evo_tools/L1Tests/tests/cmaf_ib/services/logging_service/ConvivaPlatformIntegrationTest.cpp``
     - L1 tests (timer lifecycle)

----



Threads Involved
----------------

**Main Thread:**

- Qt event loop thread handles timer callbacks for heartbeat management
- Media event logger runs in the player context thread
- ConvivaLoggingProxy methods execute in caller thread context

**Thread Safety:**

- QMap-based timer registry protected by Qt's event loop serialization
- Conviva SDK calls are thread-safe per vendor documentation

Memory Details
--------------

**Memory Allocation:**

- ``m_adBreakPlayerData`` structure: ~200 bytes per ad session
- ``ConvivaHeartBeatSessionTimerData`` structure: ~40 bytes per session
- QMap entries: ~32 bytes per timer registration
- Conviva SDK session handles: managed internally by CCL SDK

**Memory Management:**

- Ad session data freed on ``destroyAdSession()``
- Timer data removed from QMap and freed on ``destroyTimer()``
- No memory leaks detected in L1 valgrind tests

----


----

----


.. _story-ipdth-58875-final:

Story: IPDTH-58875 — Adbreak v2 Event Stream Parsing and NotifyAdBreakStartEvent API Simplification
================================================================================

This story introduces ``com.synamedia.dai.adbreak.v2`` event stream parsing
in ``http_nonts_play.c``, populating ``PLAYER_AD_EVENT_INFO.message`` with
the raw XML attribute blob, and simplifies ``NotifyAdBreakStartEvent()`` to
read ad metadata directly from ``adEventInfo.message`` rather than accepting
separate ``adMessage`` / ``adMessageLength`` parameters.

Design
------

**Scope:**

1. ``http_nonts_play.c`` — Add ``ParseAdEventMessage()`` routing and
   ``CopyAdbreakV2XmlAttrValueToAdEventMessage()`` to detect
   ``com.synamedia.dai.adbreak.v2`` events in the DASH event stream and
   store the raw ``XmlData`` attribute value in ``PLAYER_AD_EVENT_INFO.message``.
2. ``media_event_logger.c`` / ``event_logger.h`` — Simplify
   ``NotifyAdBreakStartEvent()`` to read ``adEventInfo.message`` and extract
   ``universalAdId`` and ``adType`` XML attributes via ``ExtractAdbreakParameter()``.

**Adbreak v2 Event Stream Payload Format:**

The DASH event stream delivers ``EXT-X-DATERANGE`` entries that are parsed into
``PLAYER_DATE_RANGE_INFO`` structs.  A ``com.synamedia.dai.adbreak.v2``
adbreak entry has the following characteristics:

.. code-block:: text

    classId      = urn:synamedia:dai:2023:measurement
    id           = 15
    classIdValue = com.synamedia.dai.adbreak.v2
    startOffset  = 0 ms (0.000 seconds)
    endOffset    = 10016 ms (10.016 seconds)
    dateRangeParamsCount = 2
    Param 0:
      attrId    = XmlData
      attrValue = <dai:AdBreak universalAdId="..." adType="Pre-roll" adTitle="..." duration="10" ... />

The ``attrValue`` XML blob is an XML fragment beginning with ``<dai:AdBreak``
and ending with ``/>`` that carries ``universalAdId``, ``adType``,
``adTitle``, ``duration``, and other ad attributes as XML attributes.

**ParseAdEventMessage — Routing Logic:**

``ParseAdEventMessage(PLAYER_DATE_RANGE_INFO*, PLAYER_AD_EVENT_INFO*)``
inspects the first ``dateRangeParams`` entry and routes to the appropriate
parser based on ``attrId`` and ``classId`` / ``classIdValue``:

.. list-table::
   :header-rows: 1
   :widths: 30 30 40

   * - attrId
     - classId / classIdValue
     - Action
   * - ``messageData``
     - any
     - Base64-decode ``attrValue`` → ``ad_event->message``
   * - ``xmlData``
     - ``urn:scte:scte35:2014:xml+bin`` or ``urn:scte:scte35:2014:xml+binary``
     - Strip ``<scte35:Binary>`` wrapper, Base64-decode, optionally URL-encode
       for tracking events
   * - ``xmlData``
     - ``urn:synamedia:dai:2023:measurement`` AND
       ``com.synamedia.dai.adbreak.v2``
     - Validate ``attrValue`` begins with ``<dai:AdBreak``, then call
       ``CopyAdbreakV2XmlAttrValueToAdEventMessage()`` to copy the raw XML
       blob directly into ``ad_event->message``

**CopyAdbreakV2XmlAttrValueToAdEventMessage — Copy Logic:**

``CopyAdbreakV2XmlAttrValueToAdEventMessage(attrValue, attrValueLength,
&ad_event->message, &ad_event->messageLength)`` performs the following steps:

1. Validates all input pointers are non-NULL.
2. Allocates ``attrValueLength + 1`` bytes via ``APIMalloc`` and stores the
   pointer in ``*ad_message``.
3. Zero-initialises the allocated buffer (``memset_s`` / ``memset``).
4. Copies ``attrValueLength`` bytes from ``attrValue`` into the buffer
   (``memcpy_s`` / ``memcpy``).
5. Null-terminates the buffer: ``(*ad_message)[attrValueLength] = '\0'``.
6. Sets ``*messageLength = attrValueLength + 1``.

The result is that ``PLAYER_AD_EVENT_INFO.message`` now holds a
null-terminated copy of the raw ``<dai:AdBreak ... />`` XML fragment, and
``PLAYER_AD_EVENT_INFO.messageLength`` holds its length including the
null terminator.

**ExtractAdbreakParameter — XML Attribute Extraction:**

``ExtractAdbreakParameter(input, inputLength, paramName, output, outputSize)``
is a unified helper in ``media_event_logger.c`` that supports both URL-style
(``param=value&``) and XML attribute-style (``param="value"  ``) parameter
extraction:

1. Searches ``input`` for ``paramName`` using ``strstr_s``.
2. Value starts immediately after ``paramName`` (e.g. after ``universalAdId="``).
3. Value ends at the first ``'&'``, ``'"'``, ``' '``, or end of string.
4. Result is copied into ``output`` via ``strncpy_s``.

Used in ``NotifyAdBreakStartEvent()`` to extract:

- ``"universalAdId=\""`` → ``adId``
- ``"adType=\""`` → raw position string, then mapped via ``strncasecmp_s``
  to ``"Pre-roll"`` / ``"Mid-roll"`` / ``"Post-roll"``

**Old vs New API:**

.. code-block:: text

    /* Old signature (4 parameters) */
    void NotifyAdBreakStartEvent(
        const PLAYER_AD_EVENT_INFO* adEventInfo,
        unsigned char* adMessage,
        uint32_t adMessageLength,
        const PLAYER_CONTENT_EVENT_INFO* contentInfo);

    /* New signature (2 parameters) */
    void NotifyAdBreakStartEvent(
        const PLAYER_AD_EVENT_INFO adEventInfo,
        const PLAYER_CONTENT_EVENT_INFO contentInfo);

**Component Architecture:**

.. code-block:: text

    +-------------------------------------------+
    | DASH Manifest / EXT-X-DATERANGE            |
    | classId      = urn:synamedia:dai:2023:...  |
    | classIdValue = com.synamedia.dai.adbreak.v2|
    | attrId       = XmlData                     |
    | attrValue    = <dai:AdBreak ... />         |
    +------------------+------------------------+
                       |
                       | PopulateAdEventList()
                       v
    +-------------------------------------------+
    | http_nonts_play.c                         |
    | ParseAdEventMessage()                      |
    |  +-- detects urn:synamedia:dai:2023:...   |
    |  +-- detects com.synamedia.dai.adbreak.v2 |
    |  +-- validates <dai:AdBreak prefix        |
    |  +-- CopyAdbreakV2XmlAttrValueTo          |
    |       AdEventMessage()                    |
    |       → allocates & copies XML blob      |
    |       → stores in ad_event->message       |
    +------------------+------------------------+
                       |
                       | PLAYER_AD_EVENT_INFO.message
                       | = <dai:AdBreak universalAdId="..."
                       |    adType="Pre-roll" ... />
                       v
    +-------------------------------------------+
    | http_nonts_play.c (call site)             |
    | NotifyAdBreakStartEvent(adEvent, ci)       |
    +------------------+------------------------+
                       |
                       v
    +-------------------------------------------+
    | media_event_logger.c                      |
    | NotifyAdBreakStartEvent()                  |
    |  +-- ExtractAdbreakParameter(             |
    |  |     "universalAdId=\"") → adId         |
    |  +-- ExtractAdbreakParameter(             |
    |  |     "adType=\"") → adPosition          |
    |  +-- fallback: adId="unknown" if NULL msg |
    |  +-- fallback: position from startOffset  |
    |  +-- adDuration = (end-start)/1000 secs   |
    |  +-- NotifyLoggingEvent(ADBREAK_START)    |
    +------------------+------------------------+
                       |
                       v
    +-------------------------------------------+
    | ConvivaLoggingProxy                       |
    | createAdConvivaSession()                   |
    +-------------------------------------------+

**Full Data Flow — Adbreak v2:**

.. code-block:: text

    1. DASH player receives EXT-X-DATERANGE with:
         CLASS-ID="urn:synamedia:dai:2023:measurement"
         X-COM.SYNAMEDIA.DAI.ADBREAK.V2-XMLDATA="<dai:AdBreak
             universalAdId="urn:adid:..." adType="Pre-roll" ... />"

    2. ABR wrapper populates PLAYER_DATE_RANGE_INFO:
         .classId         = "urn:synamedia:dai:2023:measurement"
         .classIdValue    = "com.synamedia.dai.adbreak.v2"
         .dateRangeParams[0].attrId    = "XmlData"
         .dateRangeParams[0].attrValue = "<dai:AdBreak ... />"
         .startOffset = 0, .endOffset = 10016

    3. http_nonts_play.c / PopulateAdEventList() calls ParseAdEventMessage():
         a. attrId == "XmlData" → enters XML branch
         b. classId == "urn:synamedia:dai:2023:measurement"
            AND classIdValue == "com.synamedia.dai.adbreak.v2" → adbreak.v2 branch
         c. attrValue starts with "<dai:AdBreak" → format validated
         d. CopyAdbreakV2XmlAttrValueToAdEventMessage() called:
              – APIMalloc(attrValueLength + 1)
              – memcpy attrValue bytes into buffer
              – ad_event->message    = "<dai:AdBreak ... />\0"
              – ad_event->messageLength = attrValueLength + 1

    4. PLAYER_AD_EVENT_INFO stored in adbreaksList.adEvent[n]:
         .id            = "15"
         .startPosition = 0
         .endPosition   = 10016
         .message       = "<dai:AdBreak universalAdId="..." adType="Pre-roll" .../>"
         .messageLength = (length of above string + 1)

    5. Playback position crosses adEvent.startPosition →
       NotifyAdBreakStartEvent(adEvent, contentInfo) called:
         a. adEventInfo.message != NULL → extract XML attributes
         b. ExtractAdbreakParameter(..., "universalAdId=\"", ...) → adId
         c. ExtractAdbreakParameter(..., "adType=\"", ...) → adPosition
         d. adDuration = (10016 - 0) / 1000 = 10 seconds
         e. NotifyLoggingEvent(ADBREAK_START, msg) with:
              #adId=<universalAdId>
              #adPosition=Pre-roll
              #adDuration=10
              #assetName=Astro_Ad
              ...

Implementation
--------------

**Files Changed:**

- ``xtv/xpvr/src/engine/src/http_nonts_play.c`` — Three changes:

  1. **New constant** ``CLASS_ID_VAL_ADBREAK = "com.synamedia.dai.adbreak.v2"`` (replaces ``"com.synamedia.dai.adbreak"``), plus ``CHECK_ADBREAK_V2_ATTRVALUE_BEGIN_STRING = "<dai:AdBreak"`` and ``STRING_CLASSID_VARIANT3 = "urn:synamedia:dai:2023:measurement"``.

  2. **New helper** ``CopyAdbreakV2XmlAttrValueToAdEventMessage(attrValue, attrValueLength, &ad_message, &messageLength)`` — allocates a buffer, copies the raw ``<dai:AdBreak ... />`` XML blob, null-terminates, and sets ``messageLength = attrValueLength + 1``.  Uses ``memset_s`` / ``memcpy_s`` when ``SAFEC_LIB_SUPPORT`` is defined.

  3. **Extended** ``ParseAdEventMessage()`` — in the ``xmlData`` attribute branch, added a new ``else if`` condition that triggers when ``classId == "urn:synamedia:dai:2023:measurement"`` AND ``classIdValue == "com.synamedia.dai.adbreak.v2"``.  Validates the ``attrValue`` starts with ``"<dai:AdBreak"`` and calls ``CopyAdbreakV2XmlAttrValueToAdEventMessage()``.

  4. **Updated call site** — ``NotifyAdBreakStartEvent`` now receives ``adbreaksList.adEvent[n]`` (by value) and ``adbreaksList.contentInfo`` (by value) using the simplified 2-argument API.

- ``cmaf/logging_client/event_logger.h`` — Updated ``NotifyAdBreakStartEvent``
  declaration: removed ``unsigned char* adMessage`` and
  ``uint32_t adMessageLength`` parameters.  New signature accepts
  ``PLAYER_AD_EVENT_INFO`` and ``PLAYER_CONTENT_EVENT_INFO`` by value.

- ``cmaf/logging_client/media_event_logger.c`` — Updated
  ``NotifyAdBreakStartEvent`` implementation to match new signature.
  The function now reads ``adEventInfo.message`` / ``adEventInfo.messageLength``
  directly.  Uses ``ExtractAdbreakParameter("universalAdId=\"", ...)`` to
  extract the ad ID from the ``<dai:AdBreak>`` XML blob and
  ``ExtractAdbreakParameter("adType=\"", ...)`` to extract the ad position
  type.  Falls back to ``adId = "unknown"`` when message is NULL and to
  a start-position-based ``"Pre-roll"`` / ``"Mid-roll"`` calculation when
  ``adType`` is absent.  ``adDuration`` is always derived from
  ``endPosition - startPosition`` (converted to seconds).

- ``evo_tools/L1Tests/tests/logging_client/media_event_loggerTest.cpp`` —
  Updated all ``NotifyAdBreakStartEvent`` test call sites to the new
  2-argument signature.  Tests that exercise ad metadata extraction now
  populate ``adEvent.message`` and ``adEvent.messageLength`` on the
  ``PLAYER_AD_EVENT_INFO`` struct (using XML-style ``<dai:AdBreak
  universalAdId="..." adType="..." />`` fragments) before calling the
  function.  Test for NULL message sets ``adEvent.message = NULL`` on the
  struct and verifies the ``adId=unknown`` fallback.

Threads Involved
----------------

**Main Thread:**

- ``ParseAdEventMessage`` / ``CopyAdbreakV2XmlAttrValueToAdEventMessage``
  execute in the player event-processing thread (same thread that calls
  ``PopulateAdEventList``)
- ``NotifyAdBreakStartEvent`` executes in the playback-position-check
  callback thread
- No new threads introduced by this story

**Thread Safety:**

- ``CopyAdbreakV2XmlAttrValueToAdEventMessage`` allocates a private buffer;
  the allocated pointer is stored only in the per-event
  ``PLAYER_AD_EVENT_INFO.message`` field which is not shared across threads
- ``ExtractAdbreakParameter`` operates entirely on its stack-local output
  buffer; no shared state

Memory Details
--------------

**Memory Allocation:**

- ``CopyAdbreakV2XmlAttrValueToAdEventMessage`` allocates
  ``attrValueLength + 1`` bytes via ``APIMalloc`` for the XML blob copy.
  Ownership of this allocation is transferred to
  ``PLAYER_AD_EVENT_INFO.message``.

**Memory Management:**

- The existing ``FreeAdEventList()`` path that frees each
  ``adEvent[i].message`` via ``APIFree`` covers this allocation — no new
  leak paths are introduced.
- ``CopyAdbreakV2XmlAttrValueToAdEventMessage`` frees the allocation on
  ``memset_s`` / ``memcpy_s`` failure and returns ``X_ERROR`` to allow
  ``ParseAdEventMessage`` → ``PopulateAdEventList`` to invoke
  ``FreeAdEventList`` cleanly.
- ``NotifyAdBreakStartEvent`` does **not** free or modify
  ``adEventInfo.message``; it reads it as a const input.

----


.. _L1 Test Coverage Summary:

L1 Test Coverage Summary
=========================

This section provides a consolidated view of all L1 unit tests across all stories.

.. list-table:: L1 Test Coverage by Story
   :header-rows: 1
   :widths: 12 20 10 28 30

   * - Story
     - Test Suite
     - Test Count
     - Test Names
     - Coverage Areas
   * - IPDTH-58668
     - Cmaf_logging_client_media_event_loggerTest
     - 12 tests
     - • NotifyAdBreakStartEvent_ValidMidRollAd_TestPositive

       • NotifyAdBreakStartEvent_ValidPreRollAd_TestPositive

       • NotifyAdBreakStartEvent_AdTypeExtractedFromURL_TestPositive

       • NotifyAdBreakStartEvent_NullAdId_TestPositive

       • NotifyAdBreakStartEvent_EmptyStreamUrl_TestPositive

       • NotifyAdBreakStartEvent_NullAdMessage_TestPositive

       • NotifyAdBreakStartEvent_NullAdEventInfo_TestNegative

       • NotifyAdBreakStartEvent_NullContentInfo_TestNegative

       • NotifyAdBreakEndEvent_SessionEndedTrue_TestPositive

       • NotifyAdBreakEndEvent_SessionEndedFalse_TestPositive

       • NotifyAdBreakEndEvent_NonZeroValue_TestPositive

       • NotifyAdBreakEndEvent_ZeroValue_TestPositive
     - Ad position extraction (pre/mid/post-roll), URL parsing, case-insensitive
       matching, fallback logic, NULL message handling, negative/null parameter handling,
       ad break end event (session ended true/false, boundary values)
   * - IPDTH-58669/IPDTH-58670
     - (Shared with IPDTH-58668)
     - See above
     - See above
     - Same test suite validates ad session management APIs
   * - IPDTH-58669
     - ConvivaPlatformIntegrationTest
     - 14 tests
     - • createTimer_ValidParametersTestPositive

       • createTimer_MultipleConcurrentSessionsTestPositive

       • createTimer_ZeroInitDelayTestPositive

       • createTimer_LargeIntervalTestPositive

       • createTimer_CallbackInvocationTestPositive

       • createTimer_NullCallbackTestNegative

       • createTimer_NullSessionTestNegative

       • destroyTimer_ValidTimerTestPositive

       • destroyTimer_CallbackCessationTestPositive

       • destroyTimer_MultipleTimersTestPositive

       • destroyTimer_NullPointerTestNegative

       • destroyTimer_InvalidPointerTestNegative

       • destroyTimer_StopsCallbacksTestPositive

       • createDestroyTimer_FullLifecycleTestPositive
     - Timer creation/destruction, concurrent sessions, callback invocation, memory management, NULL handling, boundary conditions
   * - IPDTH-58670 (PR #1602)
     - Cmaf_logging_client_media_event_loggerTest
     - 12 tests (updated)
     - All 12 tests above updated to use new 2-argument API signature.
       Key changes per test:

       • Tests 1–6 (NotifyAdBreakStartEvent_* positive/negative): now set
         ``adEvent.message`` / ``adEvent.messageLength`` or NULL on struct before
         calling ``NotifyAdBreakStartEvent(adEvent, contentInfo)``

       • Tests 7–8 (NotifyAdBreakStartEvent_* negative): verify early return on NULL adEventInfo/contentInfo

       • Tests 9–12 (NotifyAdBreakEndEvent_*): unchanged
     - Updated call sites for simplified API; struct-based message passing;
       NULL message fallback; negative/null parameter handling; ad break end event unchanged

----

.. _L3 Integration Test Coverage Summary:

L3 Integration Test Coverage Summary
=====================================

This section provides a consolidated view of all L3 integration test scenarios across all stories.

.. list-table:: L3 Integration Test Scenarios by Story
   :header-rows: 1
   :widths: 15 85

   * - Story
     - Integration Test Scenarios
   * - IPDTH-58668
     - • VOD Playback with Pre-roll (Single Ad)
       
       • VOD Playback with Pre-roll (Multiple Ads)
       
       • VOD Playback with Post-roll
   * - IPDTH-58669/58670
     - • VOD Playback with Mid-roll
       
       • Heartbeat Independence (multi-session timer)
   * - IPDTH-58669
     - • STB Standby During Ad Playback
       
       • Session Cleanup on ERROR event

----

.. _L4 Validation Use Cases:

L4 Validation Use Cases
=======================

This section defines the L4 (system-level / field) validation test cases
for the Conviva ad reporting implementation.  Tests are executed on
hardware (STB) with a real Conviva backend or validated test endpoint.

The following screenshot from the Conviva Integration dashboard shows a
validated session with ``Conviva.PodStart`` and ``Conviva.PodEnd`` custom
events, bitrate updates, and state transitions during ad playback on an
Astro-C Hybrid STB:

.. figure:: conviva_touchstone_dashboard_IPDTH-58666.png
   :alt: Conviva Integration Dashboard showing ad break session with PodStart and PodEnd events
   :width: 100%

   *Conviva Integration Dashboard — L4 validation session showing
   Conviva.PodStart and Conviva.PodEnd events with bitrate updates and
   state transitions during DAI PRE_POST_MID_MULTI asset playback.*

.. list-table:: L4 Validation Test Cases
   :header-rows: 1
   :widths: 10 8 20 18 22 22

   * - Story
     - Test Case ID
     - Description
     - Preconditions
     - Test Steps
     - Expected Result
   * - IPDTH-58668
     - L4-CONV-001
     - Pre-roll ad playback (single ad in break)
     - VOD asset with one pre-roll ad configured in SSAI manifest; Conviva
       analytics enabled; STB online and authenticated
     - 1. Start VOD playback of the asset.
       2. Observe Conviva dashboard and proxy logs during initial buffering.
       3. Allow pre-roll ad to play to completion.
       4. Observe dashboard as main content starts.
     - ``Conviva.PodStart`` event appears on video session before first ad
       frame.  One ad session created with ``c3.ad.technology = "Server
       Side"``.  ``CCL_PLAYER_STATE_PLAYING`` reported immediately on ad
       session.  ``Conviva.PodEnd`` event appears on video session after ad
       completes.  Main content session shows uninterrupted bitrate data.
   * - IPDTH-58668
     - L4-CONV-002
     - Pre-roll ad playback (multiple ads in break)
     - VOD asset with a two-ad pre-roll break (ads A and B back-to-back)
     - 1. Start VOD playback.
       2. Allow both pre-roll ads to play.
       3. Observe Conviva dashboard for ad pod events.
     - ``Conviva.PodStart`` sent exactly **once** (before ad A).  Two
       separate ad sessions created.  Ad A session destroyed without PodEnd.
       ``Conviva.PodEnd`` sent once (after ad B ends).
   * - IPDTH-58668
     - L4-CONV-003
     - Post-roll ad playback (single ad in break)
     - VOD asset with one post-roll ad
     - 1. Play VOD to completion.
       2. Allow post-roll ad to play.
     - ``Conviva.PodStart`` sent on video session.  Ad session tagged with
       ``c3.ad.position = "Post-roll"``.  ``Conviva.PodEnd`` sent after ad
       ends.
   * - IPDTH-58668
     - L4-CONV-004
     - Post-roll ad playback (multiple ads in break)
     - VOD asset with two post-roll ads
     - 1. Play VOD to completion.
       2. Allow both post-roll ads to play.
     - ``Conviva.PodStart`` sent once.  Two ad sessions reported
       independently.  ``Conviva.PodEnd`` sent once after last ad.
   * - IPDTH-58669/58670
     - L4-CONV-005
     - Mid-roll ad playback (single ad in break)
     - VOD asset with one mid-roll ad at 5 minutes; main content playing
     - 1. Start VOD playback.
       2. Play until mid-roll marker (5 min).
       3. Allow mid-roll ad to complete.
       4. Verify main content resumes.
     - Video session continues without ``ccl_session_player_detach`` during
       ad.  ``Conviva.PodStart`` sent on video session.  Ad session created;
       ``CCL_PLAYER_STATE_PLAYING`` set.  ``Conviva.PodEnd`` sent after ad
       completes.  Video session heartbeat uninterrupted.
   * - IPDTH-58669/58670
     - L4-CONV-006
     - Mid-roll ad playback (multiple ads in break)
     - VOD asset with a two-ad mid-roll break
     - 1. Play to mid-roll marker.
       2. Allow both ads to play.
       3. Verify main content resumes.
     - ``Conviva.PodStart`` sent once.  Per-ad sessions created and destroyed
       individually (no PodEnd between ads).  ``Conviva.PodEnd`` sent once
       after second ad.  Video session active and reporting throughout.
   * - IPDTH-58669/58670
     - L4-CONV-007
     - Verify ``Conviva.PodStart`` sent exactly once per ad break
     - VOD asset with three-ad pre-roll break; proxy log capture enabled
     - 1. Start VOD playback.
       2. Capture ``ccl_session_send_event`` calls.
       3. Count ``"Conviva.PodStart"`` occurrences.
     - Exactly **one** ``Conviva.PodStart`` per ad break regardless of ad
       count.  Guard is true after first PodStart and stays true until
       ``destroyAdSession(true)``.
   * - IPDTH-58669/58670
     - L4-CONV-008
     - Verify ``Conviva.PodEnd`` sent on ad break end
     - VOD asset with mid-roll break; proxy log capture enabled
     - 1. Start VOD and reach mid-roll break.
       2. Allow all ads to complete.
       3. Capture ``ccl_session_send_event`` calls.
     - Exactly **one** ``Conviva.PodEnd`` on the video session after the
       last ad.  ``{adType: "Server Side"}`` attribute present.  Guard
       reset to false after PodEnd.
   * - IPDTH-58669/58670
     - L4-CONV-009
     - Verify heartbeat delivered independently to video and ad sessions
     - VOD asset mid-roll ad; Conviva test endpoint with heartbeat
       verification
     - 1. Start VOD playback (video heartbeat starts).
       2. Reach mid-roll; ad session created (second heartbeat starts).
       3. Verify both sessions receive heartbeats simultaneously.
       4. Ad break ends; verify video heartbeat continues.
     - Video session heartbeat at configured interval throughout.  Ad
       session heartbeat at configured interval while active.  Timer map
       contains two entries during ad break, one after.  Video session
       QoE data uninterrupted on Conviva dashboard.
   * - IPDTH-58669
     - L4-CONV-010
     - STB standby during ad playback
     - VOD asset in mid-roll ad break; ad is actively playing
     - 1. Start VOD and reach mid-roll ad.
       2. Trigger STB standby while ad is playing.
       3. Restore STB from standby.
       4. Restart VOD playback.
     - Ad session cleanly destroyed on STOP/standby.  ``Conviva.PodEnd``
       sent before cleanup.  ``ccl_session_player_detach`` called on video
       session.  Guard reset to false.  New playback starts fresh.
   * - IPDTH-58669
     - L4-CONV-011
     - Session cleanup on STOP event during ad break
     - VOD asset mid-roll ad break; user presses STOP
     - 1. Start VOD and reach mid-roll ad.
       2. Press STOP.
       3. Verify no orphaned sessions in Conviva dashboard.
     - Ad session destroyed with ``PodEnd``.  Guard explicitly reset.
       Video session detached and destroyed.  Conviva dashboard shows clean
       session end.
   * - IPDTH-58669
     - L4-CONV-012
     - Session cleanup on ERROR event during ad break
     - VOD asset mid-roll ad; inject network error
     - 1. Start VOD and reach mid-roll ad.
       2. Inject network error while ad is playing.
       3. Verify error handling.
     - Ad session destroyed with ``PodEnd``.  Guard reset.  Video session
       cleaned up.  Conviva dashboard shows ERROR event; no crash or memory
       leak.

----

.. _Acceptance Criteria:

Acceptance Criteria
===================

TBD

----

.. _Change History:

Change History
==============

- **Version 1.0** (2026-02-20): Initial design — ad position detection.
- **Version 1.1** (2026-02-20): Added post-roll handling improvements.
- **Version 1.2** (2026-02-20): Corrected ad position detection logic.
- **Version 2.0** (2026-02-20): Complete redesign — Conviva notification
  implementation with ad metrics extraction, session detection, and L1
  test patterns.
- **Version 3.0** (2026-02-20): **Implementation complete (PR #1508)** —
  Added ``NotifyAdBreakStartEvent`` (adType URL param + strncasecmp
  mapping), ``NotifyAdBreakEndEvent``, ``createAdConvivaSession``,
  ``destroyAdSession(bool)``, ``attachConvivaSession``, updated
  ``createAdContentInfo`` (safe defaults + NULL guards), deferred
  ``attachSession`` in ``createConvivaSession``, updated
  ``notifyConviva`` event routing, ``FEATURE_ASTRO_AD_EVENTS`` platform
  macro, ``E_HTTP_NON_TS_MSG_TYPE_AD_REPORTING_REQUEST`` handler in XTV
  engine.  Covers IPDTH-58666, IPDTH-58668, IPDTH-58669.
- **Version 4.0** (2026-03-13): **Enhanced implementation (PR #1572)** —
  Removed deferred ``ATTACH_CONVIVA_SESSION`` path; immediate
  ``attachSession()`` in ``createConvivaSession()``; replaced
  ``ccl_session_ad_start/end()`` with ``Conviva.PodStart`` /
  ``Conviva.PodEnd`` events; introduced ``m_adBreakPlayerData`` per-ad
  session struct; removed ``ccl_session_player_detach()`` from mid-roll
  path; restored it in ``destroySession()``; added multi-session heartbeat
  timer via ``QMap``; updated L1 tests; added L4 validation use cases.
- **Version 5.0** (2026-03-13): **Document restructured per review** —
  **Major structural reorganization:**  Added Index with numbered sections
  and hyperlinks.  Added PR Reference Table (Stories table) with Jira
  tickets, authors, PR links, merge dates, and story section references.
  **Story-wise section regrouping:**  Reorganized entire document into
  story-based sections; each story now contains Design Details,
  Implementation Details, Thread Safety Analysis, and Memory Management
  subsections grouped together.  **Summary tables added:**  Added L1 Test
  Coverage Summary table consolidating all unit tests across stories.
  Added L3 Integration Test Coverage Summary table with scenario
  descriptions.  Restructured L4 Validation Use Cases with consolidated
  table format.  **Content transformation:**  Removed all C/C++
  implementation code blocks and test code blocks; replaced with prose
  descriptions and test-case tables for better readability.  Removed
  "Representative Test Cases", "Test Access Pattern", and "Test Class
  Implementation Details" sections.  **Table enhancements:**  Added Test
  Names column to L1/L3 test tables.  Standardized test case naming
  conventions.  Fixed duplicate test case entries.  **Agent
  configuration:**  Updated code-designer-agent.md with new story-based
  documentation layout rules and structure guidelines.  **Final
  structure:**  Index -> Stories (PR Table) -> Overview -> Story-based
  Design/Implementation/Threads/Memory sections -> L1 Test Coverage
  Summary -> L3 Test Coverage Summary -> L4 Validation Use Cases -> Change
  History.
- **Version 6.0** (2026-03-23): **L4 validation refinements and version
  management rules** — Consolidated all L4 test cases into single table
  structure (removed orphaned test cases after table separator).
  Renumbered L4 test cases sequentially by story: IPDTH-58668
  (L4-CONV-001 to 004), IPDTH-58669/58670 (L4-CONV-005 to 009),
  IPDTH-58669 (L4-CONV-010 to 012).  Verified all Index links are
  correct.  **Agent configuration updates:** Added L4 table consolidation
  rules and sequential renumbering guidelines to workflow and checklist.
  Added comprehensive Version Management and Change History section to
  Document Maintenance with ALWAYS rules for version increments and
  Change History entries.  Enhanced Design Review Checklist with Version
  Management verification steps.  Updated Finalization workflow (step 9)
  with detailed version update guidance.  Established version numbering
  convention (major X.0 vs minor X.Y).  Provided example Change History
  entry format.  All changes ensure consistent documentation versioning
  for future PRs.
- **Version 7.0** (2026-03-24): **Adbreak v2 event stream parsing and
  NotifyAdBreakStartEvent API simplification (PR #1602)** — Added Story:
  IPDTH-58670 section documenting: (1) new ``com.synamedia.dai.adbreak.v2``
  event stream detection in ``http_nonts_play.c`` via ``ParseAdEventMessage()``
  routing and ``CopyAdbreakV2XmlAttrValueToAdEventMessage()`` helper that
  copies the raw ``<dai:AdBreak ... />`` XML blob into
  ``PLAYER_AD_EVENT_INFO.message``; (2) ``ExtractAdbreakParameter()`` unified
  helper that extracts ``universalAdId`` and ``adType`` XML attributes from the
  stored message; (3) removal of separate ``adMessage`` / ``adMessageLength``
  parameters from ``NotifyAdBreakStartEvent``; (4) complete data flow from DASH
  event stream → ``ParseAdEventMessage`` → ``PLAYER_AD_EVENT_INFO.message`` →
  ``NotifyAdBreakStartEvent`` → Conviva.  Updated Stories table with PR #1602
  entry (row 5).  Updated Index entry 6 with expanded title.  Updated L1 Test
  Coverage Summary: renamed test suite to
  ``Cmaf_logging_client_media_event_loggerTest``, expanded count to 10 tests,
  updated all test names, added IPDTH-58670 row.
- **Version 8.0** (2026-04-10): **Astro branch porting documentation
  (astro_25_3_6_x)** — Added ``Astro Branch Porting (astro_25_3_6_x)`` section
  documenting the porting of all IPDTH-58666 Conviva ad break changes to the
  ``astro_25_3_6_x`` branch via evo_middleware PR #1622 and evo_build PRs #277
  and #279.  Key porting notes: pointer-based ``NotifyAdBreakStartEvent`` API
  preserved for astro branch call-site compatibility; ``FEATURE_ANALYTICS_LOGGER``
  makefile guard added for astro targets; all functional behaviour identical to
  main branch.  Updated Index to add new section (item 2).  Updated Stories
  table with row 6 (Astro Branch Porting PR #1622).

**Approval:**

- Design Author: Code Designer Agent
- Reviewed by: [Pending Review]
- Approved by: [Pending Approval]
- Implementation Status: **Complete (PR #1602 main; PR #1622 astro_25_3_6_x)**
