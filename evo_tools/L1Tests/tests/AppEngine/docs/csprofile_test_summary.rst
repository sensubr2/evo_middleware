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

Duplicate non-personal-bit attribute tags retain the first parsed value, including
empty lists. Later payloads are bounds-checked and skipped without replacement
allocations; length-prefixed strings are consumed using their encoded lengths.
Truncated duplicate payloads reject only the candidate and preserve accepted data.
Repeated bitNumberOR/bitNumberAND tags remain supported as linked rows within the
existing combined row/value limits.

Profile element allocations use the private typed
``AllocateMemoryForProfileElements`` helper, which preserves the allocator's
STATUS and computes sizes for nodes, attribute objects, lists and personal-bit
rows/values. ``DeAllocateMemoryForProfileElements`` centralizes release and
clears pointers after successful freeing and propagates failures to the cleanup
owner. Existing initialization and allocation-failure rejection behaviour are
unchanged; Step 5 below bounds nested cleanup and retains failed allocations.

The test suite for `csprofile` primarily targets the `CSPROFILE_GenerateProfileIdList` function. This function is responsible for generating a list of applicable channel segmentation profile IDs by processing profile data (typically from a binary file) and considering various STB attributes. The tests aim to ensure the robustness and correctness of this process by covering:

The current checked-in suite comprises 120 active test cases.

Processing control (Step 2)
--------------------------

``PROFILE_CONTEXT`` owns an explicit private processing phase:
IDLE, PARSING, EVALUATING or CLEANUP. ``CSPROFILE_IsProcessing`` reports whether
Profile work is active, including attribute-only evaluation. A direct generation
request while busy does not read or replace the active dataset or reset its
cursor/timer. Acquisition separately coalesces MHC notifications for later work.

``CSACQUISITION_ProfileProcessingComplete`` is notified after processing becomes
idle, both for synchronous rejection and after the final evaluation
slice. Read, parse, allocation and STB-attribute failures also finish ownership.
The L1 support translation unit redirects this notification to the Profile mock
so acquisition state cannot leak into an independent Profile test.

Failure to schedule an evaluation continuation logs an error, retains the parsed
master and last completed result, marks refresh-required, resets the cursor and finishes
the job without storing a completed version or rematching promo. No automatic
timer retry is added. Inactive evaluation callbacks are ignored.

Three focused regressions cover active-job preservation and exactly-once
completion, read/parse/allocation/attribute failures, and evaluation-timer failure.
Existing timer/cursor regressions now finish the current evaluation before
starting a replacement, matching the accepted finish-current-then-latest policy.

Step 2 established processing ownership and Step 3 introduced buffered parsing.
Step 4 below replaces the five-Profile/five-second evaluation batches with
item-level continuations. The attribute coalescing window remains 30 minutes.

Buffered parsing slices (Step 3)
-------------------------------

Generation opens the TMPFS Profile file, schedules a 10-ms AppEngine continuation
and returns without reading/parsing the payload. Without TMPFS, generation logs
the unsupported configuration and finishes without file I/O. The private parse
job owns a 256-byte reader buffer, candidate list, entry/attribute/item cursors
and personal-bit row tails. No complete binary input allocation is made.

Each continuation performs at most 32 parser steps and one buffer refill.
List entries, personal-bit values and duplicate entries are individual steps;
duplicate strings use their encoded length, including 255-byte strings.
Partial scalars/strings are retained across refills. A positive short read is
rejected, as are read errors, invalid/truncated descriptors and trailing bytes.
Parser job/attribute initialization uses ``memset_s`` with the complete object
capacity. Buffer compaction uses overlap-safe ``memmove_s`` with the complete
buffer capacity and skips empty moves. Initialization/compaction errors are
logged and reject processing without replacing the accepted definitions.
Three regressions cover these Safe C failure paths; existing boundary tests
exercise successful compaction and resumption.
All candidates remain unpublished until declared Profiles reach exact EOF and
the reader closes successfully. The existing same-version header fast path,
first-occurrence ordinary attributes and repeated personal-bit rows are retained.

Private jobs are accessed through ``CSPROFILE_GET_PARSE_JOB`` and
``CSPROFILE_GET_EVALUATION_JOB`` into function-local pointers, not by direct
references to their backing globals. Each job owns its continuation-token
counter; no separate token global is used. The counter is preserved when a
job is initialized, when initialization fails, and across L1/L2 state resets.
The direct-memory test seam also preserves it when retaining failed cleanup.
Timer tokens change on every scheduled continuation and survive test resets.
Stale, cancelled and duplicate callbacks cannot advance a later job. Test reset
cancels a pending millisecond timer, closes an owned reader and frees a partial
candidate; the executing timer is left to the dispatcher.

Close failure rejects the candidate, retains the reader and MHC ownership, and
requests a 1-second close retry. If that retry timer also cannot be created,
processing remains visibly blocked in CLEANUP rather than releasing an open
input. Step 5 adds recovery on a later acquisition/generation request.
Ordinary parser/timer failures
close and release processing ownership. No success/completion is reported while
reader close is outstanding.

An attribute-update event during parsing is coalesced until parsing/close finishes.
It cannot start evaluation on the old master while the candidate is incomplete.
After a rejected replacement, a pending attribute update can still evaluate the
retained master. Acquisition's Step 2 pending-latest policy is unchanged.

Thirteen new regressions cover start/yield/publication, 250-entry CA OR and AND
lists, 255 personal-bit values, all 255 Profile IDs, long duplicate strings,
buffer-boundary values/strings, streamed truncation/trailing data/read errors,
all candidate allocation failures, initial/continuation timer failures,
open/close failures, close-retry exhaustion, stale/reset callbacks, busy requests,
same-version skipping and interleaved attribute updates.

Legacy behavior fixtures explicitly drain queued parser callbacks; dedicated
slice cases call the production start interface directly and dispatch one timer
at a time. File/timer dependencies use Profile-only test redirects so combined
L1 suites do not gain duplicate global file/timer definitions. The direct memory
parser seam drives the same state machine, not a second grammar.

These are operation/I/O quotas, not a guaranteed wall-clock deadline: one file
API or allocation may block. Step 5 bounds old/candidate cleanup; STB-attribute
retrieval remains synchronous. Strict single-dataset mode and target
UI/latency/peak-memory validation remain later work.

Item-level evaluation slices (Step 4)
------------------------------------

``PopulateApplicableProfiles`` initializes a private ``PROFILE_EVALUATION_JOB``
and schedules a 10-ms AppEngine continuation. There is no synchronous first
batch. Each callback performs at most 32 evaluation steps. A step handles one
list comparison, one personal-bit value, one OPPV-slot read, or a bounded stage
transition; per-Profile CA classification is also resumable. A single external
card API can still exceed the desired latency; these are operation quotas.

The job retains stage/list/row/OPPV-slot cursors, one 256-byte OPPV scratch
buffer, a small scalar STB-attribute copy and a capacity-limited working ID list.
No full binary, rules or personal-bit data snapshot is allocated. Personal-bit
and CA data continue to use their existing live getters.

Matching remains cheap-first: OTHER, bouquet, platform, ZIP, pure-linear CA AND,
pure-linear CA OR, personal-bit AND, personal-bit OR, mixed/OPPV CA AND and OR.
AND rows are alternatives; every received OR row remains a constraint. Missing
lists differ from received empty lists. CA conditions preserve sign handling
and original item order. Each OPPV condition now starts with an independent
found state, fixing the prior carry-over from a different condition. OPPV
no-data/read-error negative-sign semantics are retained with explicit logging;
truncated/oversized records and slot-index exhaustion abort rather than decode
stale scratch bytes or wrap the slot counter. Platform conversion failure also
aborts without publishing a candidate result.

Completed IDs, count and version remain unchanged while working IDs are built.
Publication occurs only after all required Profiles finish, or the existing
applicability capacity is reached. Storage and promo rematching retain their
existing call order after publication. Timer/Safe C/evaluation failures preserve
the last completed result and accepted definitions, set refresh-required and
finish processing; no success result or partial IDs are published.

Attribute-update events during evaluation coalesce into one follow-up pass,
without resetting a partially evaluated Profile. Updated scalar attributes do
not alter the current job's copy. The existing 30-minute notification window is
unchanged, including attribute changes during the first evaluation before IDs
are available. The processing/acquisition gate remains held through a pending pass.
Card removal cancels evaluation, makes card-dependent results unavailable and
retains accepted definitions. Card ready reevaluates those definitions without
reopening a deleted acquired file. Generation tokens reject stale, duplicate
and cancelled callbacks; resets cancel both parse and evaluation continuations
before freeing their borrowed nodes.

Twelve focused regressions cover 255 Profiles with 250 CA AND and 250 CA OR
conditions each, bounded/non-repeated OPPV slot reads, independent found state,
255-value AND/OR rows, scalar/event coalescing, continuation failure/retry,
Safe C initialization failures, platform conversion failure, short OPPV records, card removal/ready and stale
callbacks after reset. Legacy tests explicitly drive the new callbacks instead
of relying on five-second timer registrations. Production debug additions are
plain start/completion/error prints, not per-slice events or timing instrumentation.

Ownership and cleanup (Step 5)
-----------------------------

``ReleaseProfileData`` now performs at most 32 cleanup steps per call using a
persistent ``PROFILE_RELEASE_CONTEXT``. A step frees one allocation or advances
a bounded ownership stage. Personal-bit value arrays and row nodes are separate
steps; row/profile links advance only after successful freeing. A child-free
failure stops cleanup before its parent is freed. The remaining root and stage
stay owned, so retries cannot lose allocations or double-free earlier children.

Successful EOF and reader close still establish candidate acceptance. Publication
transfers the old master into the parse job's cleanup root without creating a
third dataset. ``candidate_published`` prevents repeated ownership transfer.
Rejected data instead leaves the old master unchanged and cleans only the
candidate. Borrowed parser tails/row pointers and evaluation row/cursor references
are cleared before their backing nodes can be released.

Cleanup runs on the existing tokenized AppEngine parse continuation while the
processing phase is CLEANUP. Ordinary progress requests a 10-ms continuation;
close/free failure requests a 1-second retry. A timer registration failure keeps
ownership and processing visibly blocked. ``CSPROFILE_RetryCleanup`` allows a
later acquisition/generation request to reschedule blocked cleanup without
opening a new file or resetting active work. Repeated retry calls with a pending
continuation do not register another timer. ``FinishProfileProcessing`` cannot
handoff to acquisition while a reader, cleanup root or continuation is owned.

Evaluation waits until cleanup finishes. Completed IDs/version remain available
during replacement cleanup unless card removal explicitly invalidates them.
Evaluation failures do not roll back already accepted definitions. Successful
evaluation clears refresh-required; storage/promo publication order is unchanged.

Card removal invalidates results in every processing phase. During parsing it
cancels logical parser work, rejects the candidate and closes/cleans it; during
evaluation it cancels the working result. Idle or cleanup removal retains accepted
definitions. An explicit removed-card flag prevents getters reporting READY from
restarting evaluation before a card-ready event. Card ready or matured attribute
events during cleanup coalesce until ownership finishes, then evaluate the
appropriate accepted master. Cancellation failures are logged; generation tokens
make remaining queued callbacks harmless.

Ten new regressions plus the extended blocked-close test cover 255 retired
Profiles with nested arrays (2,550 allocations), every free-failure position in
rejected/retired trees, blocked cleanup continuation recovery, idle/parser/cleanup
card changes, failed timer cancellation, attribute events during rejected-data
cleanup and retrying reset cleanup without closing a reader twice. Existing L1/L2
reset seams cancel continuations before releasing borrowed nodes and retain
ownership rather than zeroing state on cleanup failure. Successful reader close
is recorded before freeing allocations, so a later cleanup retry cannot close
an already closed handle.

Cleanup quotas do not impose a wall-clock deadline on a single free/close API.
Basic STB acquisition, storage and promo rematching remain synchronous. No strict
single-dataset flag, extra binary/rule snapshot, worker thread or debug timing
state is added.

Completed-result storage comparison
-----------------------------------

``StoreProfileInfo`` compares completed version, applicable count and active IDs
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

``CSPROFILE_EOF_BREAK`` and ``CSPROFILE_EOF_RETURN``
wrap the shared ``CSUTIL_HAS_BYTES`` predicate, snapshot each bound once and log
function, line, offset, size and required bytes. The buffered reader uses the
same predicate before each requested span; personal-bit setup validates the
whole row's remaining payload before allocation.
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
``ParseZipCodeAttribute``, ``ParseCAServiceIdAttribute`` (shared CA OR/AND decoder),
``ParsePlatformTypeAttribute``,
``ParseOtherAttribute`` and ``ParsePersonalBitAttribute``.
Personal-bit OR/AND share the same wire format and parser, retaining the actual
tag in the parsed descriptor. ``StartProfileAttribute`` commits a count and
allocation once, before resumable item decoding. The job-owned
``PROFILE_ATTRIBUTE_PARSE_CONTEXT`` holds attribute/item progress and personal-bit
counters/tails; the input reader owns size, offset and buffered bytes.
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
The comparison scratch context remains local; parsing progress survives callbacks
inside the private active job.

The five dispatch regressions cover combined bouquet/ZIP/other constraints,
received empty lists versus absent attributes/missing storage, signed linear
CA OR/AND rules, independent alternative AND lists, and case-insensitive
platform matching.
Existing parsing tests continue to cover malformed input, all-array allocation
failures, repeated attributes, truncations and transactional cleanup.

SafeC memory operations
----------------------

Candidate initialization, ownership-transfer clearing and owner cleanup use
``memset_s`` with the actual destination capacity. With ``SAFEC_LIB_SUPPORT``,
parser/evaluation job and attribute-context initialization and input compaction
check SafeC status codes. Failures reject the candidate or abort evaluation
without publishing partial results. ZIP updates and exact/prefix matching use
``memcmp_s``; comparison errors are logged and do not produce a match or update
the cached ZIP. Without SafeC, the shared standard-library memory fallbacks and
``memcmp`` are used; pointer-returning memory operations are not compared to EOK.

The ZIP regressions cover exact equality/difference, matching/mismatching wildcard
prefixes, a final-byte wildcard, a leading wildcard without a zero-byte SafeC call,
and SafeC comparison failure. L1/L2 fixtures provide real memory effects for
mocked SafeC operations; existing parser tests retain exact clearing-call counts.

Private state container (behavior-preserving)
---------------------------------------------

One static ``PROFILE_CONTEXT`` groups the accepted ``PROFILE_HEADER``,
``USHORT num_profiles``, linked ``prf_list``, ``PROFILE_USER_DATA`` (availability,
update status, USHORT evaluation index, persistent node cursor, applicable count
and refresh flag), ``APPLICABLE_PROFILES`` (completed version and IDs), and
``PROFILE_TIMERS`` (the attribute-update timer). Evaluation's millisecond
timer identity and continuation state belong to ``PROFILE_EVALUATION_JOB``.
STB attributes are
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

The historical Change B scope did not implement pending-ID storage. Step 4 above
now provides working IDs, atomic completed-result publication, coalesced update
events and card-ready cached-rule evaluation. Storage retry policy and target
peak-memory/performance acceptance remain outside Step 4; no STB acceptance is
claimed here.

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
     - The second tag is truncated before its count byte, so parsing fails and candidate allocations are released. This is not a singleton-duplicate-policy test.

**Total Test Cases: 45**
