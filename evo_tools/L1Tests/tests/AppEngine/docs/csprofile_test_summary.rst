CSProfile Unit Test Cases Documentation
=======================================

This document provides detailed documentation for the unit test cases implemented in `csprofileTest.cpp`. It includes descriptions of the test scenarios, use cases, and the expected results for each test case.

Component Under Test
--------------------

*   **Component:** Channel Segmentation Profile (CSProfile)
*   **Source File:** `csprofile.c`
*   **Test File:** `csprofileTest.cpp`

Test Suite Overview
-------------------

Subscription-state regression coverage preserves the original getter precedence:
when card-authorization retrieval fails but primary-context CA-status retrieval
succeeds, the latter status is returned and a card-not-authorised message still
sets the subscription state to DEACTIVE.

Duplicate non-personal-bit attribute tags abort the current Profile file job as
soon as the repeated tag is read, including repetitions of an empty list.
``RejectDuplicateProfileAttribute`` logs the tag/offset and returns ``NOT_OK``;
the duplicate payload and remaining records are not consumed. Candidate/input
cleanup preserves accepted definitions and completed IDs/version. No STB
evaluation, storage or promo action is started for the rejected replacement.
Repeated bitNumberOR/bitNumberAND tags remain supported as linked rows within the
existing combined row/value limits.

Profile element allocations use the private typed
``AllocateMemoryForProfileElements`` helper, which preserves the allocator's
STATUS and computes sizes for nodes, attribute objects, lists and personal-bit
rows/values. ``DeAllocateMemoryForProfileElements`` centralizes release and
clears pointers after successful freeing. Existing initialization, nested
ownership and allocation-failure rejection behaviour are unchanged.

Retained parsing ownership (Part 1)
---------------------------------

The private context now owns the full-file input buffer and candidate metadata,
list, append pointer and current node. Part 1 introduced ownership without
activating slicing; Part 5 below activates the retained state machine.

Preparation cannot overwrite retained input or a candidate. Candidate parsing
still validates the complete file before acceptance. At commit, the validated
candidate becomes accepted and the retired list becomes cleanup-owned, so a
release failure cannot lose the retired allocations or destroy the new accepted
definitions. Nested cleanup advances its owning links only after successful
freeing; failed allocations remain reachable for explicit cleanup.

Four focused ownership regressions cover preparation/reentry protection,
failed input release, partial-candidate release and retired-list release.
Node/attribute initialization uses one unconditional ``memset_s`` call with
the actual object size; the existing non-SafeC macro maps it to ``memset``.
Test reset releases
transient ownership before resetting accepted data and restores candidate defaults.

The test suite for `csprofile` primarily targets the `CSPROFILE_GenerateProfileIdList` function. This function is responsible for generating a list of applicable channel segmentation profile IDs by processing profile data (typically from a binary file) and considering various STB attributes. The tests aim to ensure the robustness and correctness of this process by covering:

Part 1 originally added five retained-ownership regressions. The later approved
single-call initialization change removed the initialization-return fault
injection case; the four remaining ownership cases also apply to fallback builds.

Whole-Profile parsing step (Part 2)
----------------------------------

``ParseProfileFileHeader`` validates the header/count and retains the existing
same-version shortcut. ``ParseProfileNodes`` consumes one complete Profile per
call using the unchanged ``ParseProfiletAttributes`` parser, which reads the
two entry-count bytes and every attribute exactly once. Its completion output
is false while more declared Profiles remain and true when all are parsed.
Failed records do not increment the completed-Profile count and remain owned
by the candidate for cleanup; another record call cannot resume an aborted parse.

``FinalizeProfileParsing`` requires all declared records and exact EOF before
transferring the candidate into accepted definitions. The compatibility
``ParseProfileFile`` compatibility driver used these helpers synchronously
during Part 2. Part 5 removes that production driver; parser-only L1 tests
compose the same helpers synchronously inside their test adapter.

Four additional regressions cover mixed four-record boundaries and independent
personal-bit state, a partially parsed second record, incomplete/trailing-data
finalization rejection and the same-version body skip. All four new cases
also apply to fallback builds.

The native L1 executable links the real Campaign implementation.
``CSCAMPAIGN_ParsePromoBlockAndPopulateData`` is not a member of
``AppEngine_cscampaignMock`` and must not be used in an ``EXPECT_CALL`` on that
mock. The direct parsing-step tests assert Profile boundaries and ownership;
they do not mock the Campaign promo API.

Evaluation and finalization split (Part 3)
-----------------------------------------

``InitializeProfileEvaluation`` clears only the working applicable-ID list.
``CompareAndPopulateApplicableProfiles`` compares one whole Profile per call,
retains the cursor/count and reports whether evaluation is complete. It does
not store, process promo or register timers. ``FinalizeApplicableProfiles``
publishes the working IDs/count/version only when the list is exhausted or
the applicable-ID capacity is reached; zero matches is a valid completed result.
Readers keep the previous completed IDs while comparison is in progress.

Part 3 separated comparison, publication, storage and the real void promo API.
Part 5 below replaces the compatibility batch timer with one-Profile
continuations and separate storage/promo callbacks. Storage errors remain
logged and observable, with no automatic storage retry or Campaign change.
Working-ID initialization now uses one unconditional ``memset_s`` call.
Allocation, parser, scheduling and storage failure handling is unchanged.

The L1 adapter counts Profile-triggered promo calls using a test-only wrapper
that delegates to the real Campaign implementation, rather than adding a
nonexistent mock method. Five new cases cover deferred publication, zero/capacity
completion, storage-error/promo sequencing and checked storage-copy rejection.
The original initialization-return fault injection case was removed after
single-call initialization was approved. Storage-copy rejection remains SafeC-only.
The completion-dependency routing regression remains part of the suite.

Profile terminal notification (Part 4)
-------------------------------------

``CSPROFILE_IsProcessing`` reports retained parsing ownership or active
evaluation. Generation without evaluation notifies acquisition once after
cleanup; sliced evaluation notifies only after final storage/promo processing.
Evaluation abort also notifies after resetting active traversal. A retained
allocation after failed cleanup remains active and must not permit reacquisition.
The Profile L1 adapter counts notifications and routes completion to a
``CSACQUISITION_ProfileProcessingComplete`` dependency mock owned by the Profile
fixture. It must not enter the real acquisition test translation unit, whose
separate acquisition mock is absent from Profile fixtures. A focused regression
checks this routing even when the dependency returns an error. Production and
L2 continue to use the real acquisition completion interface.

Activated memory-based slicing (Part 5)
---------------------------------------

Generation loads the full file into an independently owned heap buffer and closes
the file before returning. The first parsing work is scheduled, not performed
inline. ``PauseProfileProcessing`` owns a single 20-ms ``TIMERUTIL`` continuation.
Callbacks execute on AppEngine, validate the saved nonzero ``user_ref_id`` and
clear logical timer ownership before processing; the dispatcher removes the expired
registration afterward. Stale callbacks cannot advance a new job.

``PROFILE_TIMERS.user_ref_id`` is the single reference counter and current
expected callback identity; no separate global counter remains. Each registration
attempt increments it and skips zero, passing its value rather than its address.
Completion, cancellation and registration failure clear pending/timer-ID state
without clearing this reference. Both L1/L2 reset adapters preserve it across
context clearing, so an old callback cannot match the next job simply because
its reference sequence restarted.

The outer states handle header, one full Profile record, STB preparation, one
full Profile comparison, storage and promo. More records/comparisons stay in the
same phase. Exact EOF commits definitions; input/retired parsing ownership is
released before evaluation. Applicable IDs are published only on evaluation DONE.
Storage and promo each occur once in their own callback. ALL_DONE/ABORTED are
finished inline and do not schedule another timer.

Timer failure rejects incomplete work and preserves prior completed IDs. Failed
early release remains owned without an inline retry or an acquisition completion
notification. Successful terminal cleanup notifies the acquisition gate, which
performs Profile-only Sync module release/file removal before latest pending.
The callback's OK return means the timer event was handled, not that storage or
all processing succeeded; processing errors remain logged and retained in context.

Completed-result L1 tests explicitly drive their saved continuations; L2 fixtures
drive real ``TIMERUTIL_Handler`` events. No wrapper makes production generation
appear synchronous. Five new regressions verify per-Profile parse/compare limits,
separate final actions, stale tokens, registration failures, retained cleanup
ownership and evaluation refresh intent. The maximum dataset comparison checks
255 ordered one-Profile callbacks. Part 5 completed with 99 SafeC-enabled cases.

Cached update and card-ready coalescing (Part 6)
----------------------------------------------

Matured attribute updates and eligible card-ready events share one
``reevaluation_pending`` flag. Busy requests do not reset the active cursor or
replace its continuation. A request before fresh STB preparation is covered by
that snapshot; requests after preparation coalesce into one following pass.
Cached evaluation starts at STB preparation, reuses accepted definitions and
never opens or reparses a Profile file. This also allows recovery after the
download was removed following an unavailable-STB result.

``CSPROFILE_ProcessPendingUpdates`` defers while processing, carousel acquisition,
cleanup or a queued carousel lookup has priority. A queued cached request alone
does not make ``CSPROFILE_IsProcessing`` true. With no accepted definitions, it
waits for a valid download rather than reopening a removed file. Terminal
processing notifies acquisition first; successful cleanup services latest
carousel work before waking cached reevaluation.

Raw changes retain the 30-minute collection delay. Bouquet, ZIP, dunning and
subscription updates do not alter an active basic-attribute snapshot. Personal
bits and CA-service matching retain their existing live getter behavior.
Scheduling consumes the pending request before registering a timer; failure
keeps the previous result and refresh intent without an automatic retry loop.
A later eligible card-ready or matured update may retry.

Eight focused cases cover cached recovery, busy coalescing, carousel priority,
raw bouquet/dunning/subscription snapshot stability, pre-snapshot requests,
scheduling retry and missing definitions. After initialization simplification,
the SafeC-enabled suite has 106 cases after the duplicate-abort regression. Acquisition
priority is a Profile-fixture-owned mock dependency, just like completion;
it must not require an acquisition fixture's mock.

Final integration evidence (Part 7)
----------------------------------

The host L2 slicing selection executes four new checked-in component cases
and the corrected ZIP-allocation failure case. AppEngine Profile/acquisition,
file utilities and the actual APPBASE allocation/OFS/TIMERUTIL functions are
real code; the core and SafeC dependencies retain their checked-in mock
signatures. The cases verify closed full-file input before the first parsing
callback, four separate record boundaries, transactional rejection at the
fourth record and core timer registration/node-allocation failures.

The existing four-Profile HE-shaped reference encoding was also replayed
through real continuations: 7,382 bytes, four parsing and four comparison
callbacks, twelve total callbacks and applicable ID 201 at version 240.
A 255-Profile reference dataset repeats the maximum sixteen-attribute Profile
with 255-item lists: 1,439,229 bytes, 255 parsing and 255 comparison callbacks,
514 total callbacks and zero applicable IDs at version 241.
Both verify exact offsets, no resumed file reads, one storage/promo action,
terminal Sync-before-file-removal ordering and zero owned allocations at
teardown under ASan/UBSan. Reference encoding and boundary stubs are not
actual HE delivery or STB runtime evidence.

Native L1/L2 configuration was attempted but CMake is unavailable locally.
Product compilation, actual HE/carousel/card behavior and STB execution/latency
remain pending; passing host tests are not target sign-off.

Completed-result storage comparison
-----------------------------------

``StoreApplicableProfiles`` compares completed version, applicable count and active IDs
for both empty and nonempty lists. Identical empty results skip the write; an empty
result with a changed version still writes. Nonempty-to-empty transitions clear the
stored count, and changed counts or active IDs still write. Count or version
differences skip ID comparison. With equal counts and versions, each active ID is
matched to one unused stored occurrence, ignoring ordering but preserving duplicate
multiplicity. Neither list is sorted or changed by comparison. Empty lists require
no ID comparisons. Unused ID bytes are ignored for equality.
The write starts with the structure read from
storage, preserving unrelated fields and existing unused-byte behavior.

Storage read failure logs an error and does not write. Write failure logs an error
without changing the published result; a later call compares against storage again
and can retry. No automatic retry mechanism or persistence-pending state is added.
Read/write status is returned; with SafeC enabled, an ID-copy failure returns
its error without issuing a storage write. Fallback pointer-returning copy macros
are not interpreted as STATUS values.
The four regressions cover sixteen equality/change scenarios (including reordered
duplicates and different multiplicities), a reversed maximum-capacity list, read
failure and failed write followed by an explicit retry. Published ordering is
checked after storage comparison.

Personal-bit failure diagnostics
-------------------------------

Failed OR conditions and the first failed condition in each evaluated AND list
log ``PersonalBitFailure`` with the Profile ID, OR/AND type, one-based list index
(shared across OR/AND descriptors), absolute bit, expected state, actual state,
status and reason. State values are 1 (ON), 0 (OFF), and -1 (unknown actual).
Reasons distinguish ``mapping`` failure, ``read`` failure, ``no-data`` for a
successful region API response with a null buffer, and a valid-state ``mismatch``.
OR condition failures do not imply that the overall OR list fails.

The AND summary separates ``group_matched`` from ``continue_profile`` so a failed
alternative followed by another list is not mistaken for a successful match.
Read errors/missing region data also produce an error diagnostic with area and
relative bit. A diagnostic-only validity output prevents stale cached values from
being reported as actual card data; matching outcomes and API status remain
unchanged, including the existing OK/null-buffer behavior.

The regression covers OR and AND mismatches, read failure, missing data and
mapping failure. The standalone differential harness additionally checks emitted
fields/reasons for both signs and absence of failure lines for successful matches.

Private byte guards
-------------------

``CSPROFILE_REQUIRE_BYTES_OR_BREAK`` and ``CSPROFILE_REQUIRE_BYTES_OR_RETURN``
wrap the shared ``CSUTIL_HAS_BYTES`` predicate, snapshot each bound once and log
function, line, offset, size and required bytes. All 20 Profile bounds checks
use these private macros (19 break sites and one return site).
The break form sets ``status`` to ``NOT_OK`` and exits the caller's nearest loop
or switch; it deliberately has no macro-local loop. The return form returns the
specified failure value. Parser cleanup and partial offsets remain unchanged.
Null input validation stays separate from byte validation.

Both guard regressions cover exact-end success, zero bytes at EOF, truncation,
offset beyond EOF and overflow-safe bounds near the maximum ``ULONG`` value.

Private attribute handlers
--------------------------

``ParseProfiletAttributes`` reads the attribute header and dispatches each tag to
a private static parser: ``ParseProfileIdAttribute``, ``ParseBouquetIdAttribute``,
``ParseZipCodeAttribute``, ``ParseCAServiceIdAttribute``,
``ParseCAServiceIdAndAttribute``, ``ParsePlatformTypeAttribute``,
``ParseOtherAttribute`` and ``ParsePersonalBitAttribute``.
Personal-bit OR/AND share the same wire format and parser, retaining the actual
tag in the parsed descriptor. The local ``PROFILE_ATTRIBUTE_PARSE_CONTEXT``
holds the borrowed input, size, offset and personal-bit counters.
Allocation ownership stays with the candidate; partial failures still propagate
to the existing owner cleanup.

``CompareAttributes`` dispatches to private ``CompareBouquetIdAttribute``,
``CompareZipCodeAttribute``, ``ComparePersonalBitAttribute``,
``CompareCAServiceIdAttribute``,
``CompareCAServiceIdAndAttribute``, ``ComparePlatformTypeAttribute`` and
``CompareOtherAttribute`` using the fixed Change B stages below. Profile IDs
identify results and are not an applicability constraint. Unknown wire tags
still fail parsing.
The local ``PROFILE_ATTRIBUTE_COMPARE_CONTEXT`` contains list and CA scratch
storage only. Personal-bit groups use independent, function-local linked-row
traversal; no shared OR/AND cursor or previous-group match state remains.
Neither context is global or survives its calling function.

The five dispatch regressions cover combined bouquet/ZIP/other constraints,
received empty lists versus absent attributes/missing storage, signed linear
CA OR/AND rules, independent alternative AND lists, and case-insensitive
platform matching.
Existing parsing tests continue to cover malformed input, all-array allocation
failures, repeated attributes, truncations and transactional cleanup.

SafeC memory operations
----------------------

Candidate initialization, ownership-transfer clearing and owner cleanup use
``memset_s`` with the actual destination capacity. ZIP updates and exact/prefix
matching use ``memcmp_s`` directly. Profile node, attribute and working-ID
initialization each use a single unconditional call without checking its return
or branching on ``SAFEC_LIB_SUPPORT``. Existing fallback macros map
``memset_s``/``memcpy_s`` to standard memory functions when that feature is disabled.
With SafeC enabled, ZIP comparisons use ``memcmp_s`` and check its status
against ``EOK``. Without SafeC, they call standard ``memcmp`` directly;
that branch requires neither ``memcmp_s`` nor ``EOK``. There is no comparison
fallback wrapper or additional status macro in the shared header. Profile
SafeC headers are included only when ``SAFEC_LIB_SUPPORT`` is enabled.
Comparison errors are logged and do not
produce a match or update the cached ZIP.

The ZIP regressions cover exact equality/difference, matching/mismatching wildcard
prefixes, a final-byte wildcard, a leading wildcard without a zero-byte SafeC call,
and SafeC comparison failure. L1/L2 fixtures provide real memory effects for
mocked SafeC operations; existing parser tests retain exact clearing-call counts.

Private state container (behavior-preserving)
---------------------------------------------

One static ``PROFILE_CONTEXT`` groups the accepted ``PROFILE_HEADER``,
``USHORT accepted_num_profiles``, linked ``prf_list``, ``PROFILE_USER_DATA`` (availability,
update status, USHORT evaluation index, persistent node cursor, applicable count
and refresh flag), ``APPLICABLE_PROFILES`` (completed version and IDs), and
``PROFILE_TIMERS`` (attribute-update and evaluation timers). STB attributes are
separate ``CS_STB_ATTRIBUTE_INFO f_stb_attributes`` state, accessed through
``GET_STB_ATTRIBUTES_INFO()``.
State-using functions obtain a local pointer via ``CSPROFILE_GET_CONTEXT()``;
state-free helpers and parse candidates/input/size/offset remain independent.
Both versions explicitly start invalid (0xFFFF), refresh starts TRUE, statuses
start unavailable/none and all remaining state starts zero. No public API,
ownership transaction, matching, count, timing or promo behavior changes.
The live context is never copied or reset during production operations; embedded
timer addresses remain stable.

Three container regressions check pre-fixture static initialization and API
defaults, release of all 20 allocations in a two-profile/all-arrays master on reset, and
stable timer addresses across replacement/reset with both registrations cancelled.
The L1/L2 source-inclusion adapters cancel registered timers and release the owned
master before test-only reset, then restore explicit nonzero defaults. L2 fixture
cleanup uses real heap release before mock destruction and adds an NVRAM-seed/reset
API regression; full L2 execution remains a separate validation requirement.

Transactional replacement contract
----------------------------------

The private parser borrows const bytes with an explicit length, returns ``STATUS``
and separately reports ``REJECTED``, ``UNCHANGED`` or ``UPDATED`` through an output
parameter. Both accepted outcomes return ``OK``; rejection returns a failure.
A zero-initialized candidate owns its linked nodes and all nested attribute data.
``ReleaseProfileData`` releases partial candidates; only a fully parsed,
exact-EOF candidate replaces the master. NVRAM restoration supplies completed
IDs/version, not a loaded master for the same-version shortcut.

Rejected reads/parses do not alter the master, published availability, completed
version, IDs, counters or timers. An unchanged loaded master preserves an active
evaluation and pending dirty work. Attribute acquisition failure is distinct from
parser rejection; it retains the completed result and does not evaluate the new
master. Diagnostics and NVRAM writes use the completed-result version, advanced
only at evaluation completion.

The ownership regressions cover replacement and loaded/NVRAM-only version equality,
every truncated prefix of a two-profile/all-arrays fixture, all 20 candidate
allocation points across two profiles, invalid header/count/tag/trailing bytes,
repeat-array ownership, retained results, pending/dirty/unchanged evaluations,
attribute failures and completed-result version publication. Allocations are
poisoned before parsing and tracked through real malloc/free; copies use memcpy.
The personal-bit fixture accepts 16 combined descriptors with 255 total values
and rejects a 17th descriptor without changing the existing wire interpretation.

Completed Change A implementation steps
---------------------------------------

1. Migrated the accepted dataset to received-order ``CS_PROFILE_DATA`` nodes.
   Each node owns ``entry_info`` (the original one-byte attribute/value totals),
   a separately allocated ``prf_attr`` and its successor. The accepted header is
   assigned only after complete parsing and exact EOF. The completed-result
   version remains independent; the loaded-version fast path is unchanged.
2. Renamed attribute list fields and STB attribute storage. Added independent
   ``USHORT present_attrs`` flags, marked only after a successful handler.
   Retained optional/undefined values and existing absent/empty-list behavior,
   including the legacy parsed-empty-ZIP ordered-metadata outcome.
3. Replaced flat personal bits with an allocated OR/AND group array, linked rows
   inside each group and per-row signed absolute positions. Both groups share
   limits of 16 rows and 255 values; bit 15 still means OFF when set.
   Group, row and received item order are preserved.
4. Retained the ordered attribute array for this staged migration. Independent
   OR/AND row cursors consume exactly one row for each ordered occurrence,
   including skipped AND alternatives. No cheap-first evaluation or snapshot
   optimisation was introduced.
5. Migrated evaluation to a persistent linked-node cursor, preserving five-profile
   batches, five-second continuation timers, publication order, refresh handling
   and storage comparisons. A USHORT index supports all 255 profiles without
   wrapping. Replacement invalidates the old cursor before releasing its nodes;
   rejection keeps the accepted nodes and cursor.
6. Implemented complete nested cleanup of values, rows, groups, attribute lists,
   attribute blocks and nodes for truncation/allocation failure, replacement and
   test reset. Updated L1/L2 reset adapters and mock interfaces together.
7. Added focused regressions for group/row traversal after skipped alternatives,
   both-group allocation failures and every truncated prefix, presence versus
   absent/empty/undefined values, received ID publication order, expensive-before-
   cheap wire order, combined-value overflow, and 255 profiles across 51 batches.
   Active-cursor continuation is checked after rejected/unchanged deliveries and
   after replacement, including final IDs and completed versions.

Completed Change B implementation steps (Confluence-ready)
----------------------------------------------------------

1. Removed ``attributes[MAX_NUM_PROFILE_ATTRIBUTES]``, ``num_attributes``,
   all parser writes to the ordered array, the obsolete duplicate scanner and
   the shared personal-bit comparison cursors. No replacement ordering array
   was added. ``entry_info.total_num_attrs`` remains the original wire count;
   ``present_attrs`` is marked only after successful parsing.
2. Implemented the explicit short-circuit sequence:
   OTHER -> Bouquet -> Platform -> ZIP -> linear-only CA AND -> linear-only
   CA OR -> personal-bit AND -> personal-bit OR -> OPPV-containing CA AND ->
   OPPV-containing CA OR. A failing stage prevents all subsequent expensive
   card/authorization calls, regardless of received tag order.
3. Classified each CA logical group intact. All IDs below 4096 select the
   linear stage; any ID at or above 4096 defers the whole group to its OPPV
   stage. Mixed items retain received order and group short-circuit semantics;
   no items are split or sorted. Existing signs and CA/OPPV failure semantics
   are unchanged, including negative OPPV matching on failed/no-data reads.
4. Evaluated linked personal-bit rows independently of received group/tag
   placement. AND requires every value within a row and accepts any alternative
   row, even when OR tags separated those alternatives on the wire. Each OR row
   requires at least one matching value; all received OR rows remain constraints.
   Successful AND alternatives skip later alternatives. Bit 15 still encodes
   negative/OFF; no OR result or cursor leaks into AND traversal.
5. Preserved absence, received-empty-list and undefined-OTHER outcomes.
   Absent constraints are skipped; received empty bouquet/ZIP/platform/CA lists
   remain non-applicable. Empty personal-bit AND rows succeed, empty OR rows
   fail, and a missing group/row fails when its presence flag is set.
6. Retained all parsing bounds/validation, combined 16-row/255-value limits,
   candidate ownership and transactional replacement. Linked profile order,
   five-profile batches, persistent cursor, timers, refresh, result publication
   and storage behavior are unchanged. No snapshot optimisation was added.
7. Replaced the two Change A wire-evaluation-order assertions with cheap-first
   and independent-row coverage. Added focused checks for cheap-stage order,
   interleaved AND alternatives with either group received first, all four
   linear/mixed CA group classifications, OPPV boundary IDs and mixed item order,
   positive/negative/error results, and empty/short-circuit behavior. Migrated
   direct comparison fixtures to presence flags and replaced the L2 array-size
   assertion with unavailable-file/result coverage.

Validation uses the actual checked-in L1 tests through the bounded host adapter
when the registered product environment is unavailable. The user-provided
registered Linux baseline was 69 tests in two suites (27 ownership, 42 regular);
the earlier 71-test host result included supplemental host/L2 cases and is not
that baseline. Full registered L1/L2/product/STB validation and target timing or
memory acceptance are not implied by host syntax/sanitizer runs.

Change B host validation completed: 76 checked-in L1 tests in two suites
(29 ownership, 47 regular), all passing, plus 20 shuffled repetitions
(1520 additional executions). GNU89 syntax with declaration-after-statement
checking, ASan/UBSan and leak detection passed; non-PIE sanitizer builds were
used. Scoped ``git diff --check`` passed with ``core.whitespace=cr-at-eol``.
The host adapter strips product includes and supplies reduced platform types
and external declarations; production/header, adapter and L1 test bodies are
the current repository versions, without supplemental host/L2 test cases.
The registered Linux command remains
``./tests/AppEngine/Evo_AppEngine_Test --gtest_filter='*CsProfile*'``;
its Change B run, full product/L2/STB integration and target acceptance remain
not run locally (Windows CMake unavailable).

This bounded change does not implement pending-ID storage: the existing evaluator
still clears/writes the exposed ID array between batches. Atomic IDs/count/version
publication, queued-event freshness, card-ready cached-rule evaluation and
timer/storage failure recovery remain future work. Target peak memory must include
the old master, candidate and input simultaneously; no STB memory/performance
acceptance is claimed.

*   **Profile Data Handling:**
    *   Successful retrieval and parsing of profile data.
    *   Handling of errors during profile data retrieval (e.g., file not found, read errors).
    *   Handling of empty or zero-sized profile data.
    *   Validation of profile file structure, including header and record types.
    *   Correct parsing of different profile versions and attributes.
*   **STB Attribute Population:**
    *   Successful retrieval of STB attributes (e.g., card status, ZIP code, bouquet ID).
    *   Handling of scenarios where STB attributes are unavailable (e.g., card removed).
*   **Profile Matching Logic:**
    *   Correct identification of applicable profiles based on matching STB attributes with profile criteria.
    *   Handling cases with one applicable profile, multiple applicable profiles, and no applicable profiles.
*   **Error Handling and Resource Management:**
    *   Graceful handling of errors from dependent modules/APIs (e.g., `CSUTIL_GetFileData`, `APPBASE_Malloc`).
    *   Proper memory management, ensuring allocated memory is freed, especially in error paths.
*   **NVRAM Interaction:**
    *   Correctly storing the generated profile ID list and profile version information into NVRAM.
    *   Retrieving existing channel segmentation info from NVRAM.

Test Case Details
-----------------

The following table provides a detailed breakdown of the test cases, their objectives, scenarios covered, and expected outcomes.

.. list-table::
   :widths: 5 50 55 40
   :header-rows: 1

   * - Sr.No.
     - Test Case/Test Suite Name
     - Scenarios covered
     - Expected Result
   * - 1
     - ``CSPROFILE_GenerateProfileIdList_GetProfileFileDataErrorTestNegative``
     - `CSUTIL_GetFileData` with the Profile RAM path returns `NOT_OK`.
     - Function exits; `ENGAPIVideoguardGetCardStatus` not called.
   * - 2
     - ``CSPROFILE_GenerateProfileIdList_GetProfileFileDataEmptyTestNegative``
     - `CSUTIL_GetFileData` returns `OK` but with `ffs_data_size = 0`.
     - Function exits; `ENGAPIVideoguardGetCardStatus` not called.
   * - 3
     - ``CSPROFILE_GenerateProfileIdList_ParseProfileFileInvalidRecordTypeTestNegative``
     - Profile data contains an invalid record type in the header, causing `ParseProfileFile` to fail.
     - Error handled; `ENGAPIVideoguardGetCardStatus` not called; profile binary data freed.
   * - 4
     - ``CSPROFILE_GenerateProfileIdList_PopulateStbAttributeInfoCardRemovedTestNegative``
     - `PopulateStbAttributeInfo` fails due to card removal (`CA_CARD_REMOVED`). Profile data is valid and parsed.
     - Error handled; `STORAGE_API_GetChannelSegmentationInfo` not called; profile binary data freed.
   * - 5
     - ``CSPROFILE_GenerateProfileIdList_HappyPathOneProfileTestPositive``
     - All API calls succeed. Valid profile data with one matching profile (ID 100). New profile version.
     - Applicable profile list contains one profile (ID 100). NVRAM updated with count 1, ID 100, and new version. Memory freed.
   * - 6
     - ``CSPROFILE_GenerateProfileIdList_ParseProfileFileMallocFailsTestNegative``
     - `APPBASE_Malloc` fails during `ParseProfileFile` (for `profile_attribute_data`).
     - Memory allocation error handled; `ENGAPIVideoguardGetCardStatus` not called; memory freed.
   * - 7
     - ``CSPROFILE_GenerateProfileIdList_ParseProfiletAttributesMallocFailsTestNegative``
     - `APPBASE_Malloc` fails during `ParseProfiletAttributes` (for bouquet ID list within a profile attribute).
     - Memory allocation error handled; relevant memory freed.
   * - 8
     - ``CSPROFILE_GenerateProfileIdList_NoApplicableProfilesTestPositive``
     - All API calls succeed. Valid profile data, but no profiles match STB attributes (e.g., bouquet ID mismatch).
     - Applicable profile list is empty. NVRAM updated with profile count 0 and correct version. Memory freed.
   * - 9
     - ``CSPROFILE_GenerateProfileIdList_MultipleApplicableProfilesTestPositive``
     - All API calls succeed. Valid profile data with multiple matching profiles (IDs 100, 200).
     - Applicable profile list contains two profiles (IDs 100, 200). NVRAM updated with count 2, IDs 100, 200, and correct version. Memory freed.
   * - 10
     - ``CSPROFILE_HandleStbAttributeUpdate_CardNotReadyTestNegative``
     - Card status is `CA_CARD_REMOVED` when `CSPROFILE_HandleStbAttributeUpdate` is called with `CS_PROFILE_ATTRIBUTE_ZIP_CODE`. The STB attribute info is not yet populated so the function should exit before comparing attributes.
     - Function returns early; no attribute comparison; timer not started.
   * - 11
     - ``CSPROFILE_HandleStbAttributeUpdate_ZipCodeUnchangedNoUpdateTestPositive``
     - Card is ready. `ENGAPIVideoguardGetZipCode` returns the same 8-byte zip code ("123456\0\0") that is already stored in `f_attribute_info`. The comparison uses the full `MAX_ZIPCODE_STRING_LENGTH` (8 bytes), so no change is detected.
     - `memcmp` detects no change; attribute update timer NOT started; function returns without scheduling re-evaluation.
   * - 12
     - ``CSPROFILE_GenerateProfileIdList_ParseProfileBitNumberAndOverflowTestNegative``
     - Profile binary data contains 17 `CS_PROFILE_ATTRIBUTE_BITNUMBERAND` entries exceeding `MAX_NUM_BIT_ATTRIBUTES` (16). Exercises the `BITNUMBERAND` overflow guard in `ParseProfiletAttributes`.
     - Parse terminates safely after 16 entries; no buffer overflow; profile not added to applicable list; memory freed.
   * - 13
     - ``CSPROFILE_GenerateProfileIdList_InvalidSchemaTestNegative``
     - Profile binary has a valid `record_type` (``0xFA``) but an invalid `schema` byte (``0x02`` instead of ``0x01``). The private parser reports ``REJECTED``.
     - `APPBASE_Malloc` not called; `memset_s` not called; binary freed once; `ENGAPIVideoguardGetCardStatus` not called.
   * - 14
     - ``CSPROFILE_GenerateProfileIdList_ZeroProfilesTestNegative``
     - A seeded valid master is followed by a different-version replacement with ``num_profiles == 0``.
     - Replacement rejected without allocating its root or fetching attributes; old master/result retained; both input buffers freed.
   * - 15
     - ``CSPROFILE_GenerateProfileIdList_ZipCodeWrongLengthTestNegative``
     - Profile binary contains one profile with a ``ZIP_CODE`` attribute whose `string_len` is 4 instead of the required ``MAX_ZIPCODE_LENGTH`` (6). The length validation in `ParseProfiletAttributes` returns `NOT_OK`.
     - Candidate root and ZIP array released through their owner; input freed; existing master/result unaffected.
   * - 16
     - ``CSPROFILE_GenerateProfileIdList_PlatformTypeWrongLengthTestNegative``
     - Profile binary contains one profile with a ``PLATFORM_TYPE`` attribute whose `string_len` is 2 instead of the required ``MAX_PLATFORM_TYPE_LENGTH`` (4). The length validation in `ParseProfiletAttributes` returns `NOT_OK`.
     - Candidate root and platform array released through their owner; input freed; existing master/result unaffected.
   * - 17
     - ``CSPROFILE_GenerateProfileIdList_InvalidAttributeTypeTestNegative``
     - Profile binary contains one profile with a ``PROFILE_ID`` attribute followed by an unknown attribute type (``0xFF``). The `default` case in `ParseProfiletAttributes` returns `NOT_OK`.
     - Candidate root released; binary freed; attributes not fetched; existing master/result unaffected.
   * - 18
     - ``CSPROFILE_GenerateProfileIdList_OtherAttributeParsedTestPositive``
     - Profile binary contains one profile with ``PROFILE_ID = 100`` and an ``OTHER`` attribute byte ``0x55`` (all four sub-fields — box resolution, dunning state, subscription state, box type — decode to their UNDEF sentinel values). Because all fields are UNDEF, `CompareAttributes` skips every check and profile 100 matches any STB.
     - Parse succeeds; one profile-attribute-data allocation; NVRAM updated with `profiles_count = 1`, `profile_version = TEST_PROFILEVERSION_14`, `profile_ids_list[0] = 100`; `CSPROFILE_GetApplicableProfiles` returns one profile (ID 100); binary freed.
   * - 19
     - ``CSPROFILE_GenerateProfileIdList_NullBinaryPointerFromCSUTIL_TestNegative``
     - `CSUTIL_GetFileData` returns `OK` and a non-zero size but sets the profile-binary pointer to `NULL`.
     - Function exits safely through null-input handling; parsing is not attempted and no crash occurs.
   * - 20
     - ``CSPROFILE_GenerateProfileIdList_ZeroAttributesInBinary_TestPositive``
     - Crafts a valid profile binary (record_type ``0xFA``, schema ``0x01``, `num_profiles = 1`) whose single profile entry declares `num_attributes = 0` and `num_personal_bit = 0`. The valid header is accepted and `ParseProfiletAttributes` completes the zero-attribute entry without entering the attribute loop or allocating any per-attribute sub-array, so `ParseProfileFile` caches exactly one profile. STB attribute acquisition is then short-circuited by reporting the smart card as removed.
     - Parse succeeds and the zero-attribute profile is cached: `CSPROFILE_GetNumProfilesForTest() == 1`. Because the card is removed, STB attributes are not acquired, so the update status settles at `CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE` (4) and the data status stays `CS_PROFILE_DATA_STATUS_NOT_AVAILABLE` (0); the profile binary buffer is freed.
   * - 21
     - ``CSPROFILE_GenerateProfileIdList_BitNumbersCountExceedsAllocatedBuffer_TestNegative``
     - Crafts a profile whose accumulated per-attribute ``num_item`` bit-number counts exceed the ``num_personal_bit`` allocation in ``ParseProfiletAttributes``.
     - Parser rejects the payload safely (NOT_OK), no applicable profile is cached, and allocated memory is released.
   * - 22
     - ``CSPROFILE_GenerateProfileIdList_NumAttributesAtCapacityMalformedFirstAttribute_TestNegative``
     - Crafts a profile with ``num_attributes = 255`` (capacity boundary for UBYTE) and an invalid first attribute type.
     - Parser rejects the malformed attribute immediately (NOT_OK); no profile cache population; allocated memory is released.
   * - 23
     - ``CSPROFILE_GenerateProfileIdList_BitNumberOrAndValuesAbove255_OverflowGuard_TestNegative``
     - Profile payload includes BITNUMBEROR values above 255 (16-bit reads) followed by BITNUMBERAND data that drives cumulative personal-bit item count beyond ``num_personal_bit``.
     - Overflow guard path returns NOT_OK; no profile is cached; cleanup is performed without out-of-bounds writes.
   * - 24
     - ``CSPROFILE_GenerateProfileIdList_TrailingProfileDataDetected_TestNegative``
     - Structurally valid single-profile payload plus an extra trailing byte.
     - ParseProfileFile detects ``offset != profile_binary_data_size``, reports ``REJECTED``, and releases only the candidate.
   * - 25
     - ``CSPROFILE_GenerateProfileIdList_NoTrailingProfileData_ExactOffset_TestPositive``
     - Same minimal valid single-profile payload without trailing bytes.
     - ParseProfileFile reaches exact end-of-buffer (``offset == size``), parse succeeds, and one profile remains cached.
   * - 26
     - ``CSPROFILE_GenerateProfileIdList_DuplicatePlatformTypeAttribute_TestNegative``
     - Profile payload contains one valid ``PLATFORM_TYPE`` attribute followed by the same ``PLATFORM_TYPE`` tag again in the same profile.
     - The repeated tag is rejected immediately even without a payload; parsing aborts and candidate allocations are released.

**Total Test Cases: 45**
