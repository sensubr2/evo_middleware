.. _streamstaterbplaybackwithtrickmodecases:

S3_T3_StreamStateRBplaybackWithTrickModeCases
=============================================

Test Scope
----------

This test case focuses on verifying stream state transitions and behavior during Review Buffer (RB) Playback with various trick modes. It covers the following scenarios sequentially:

*   Initiating RB Playback from a live stream and then playing forward at a defined speed (`streamStateSuite.FORWARD`).
*   Transitioning from forward play to Fast-Forward (`streamStateSuite.FASTFORWARD`) within the same RB session, verifying speed change, and detecting End-Of-File (EOF), then stopping the stream.
*   After stopping, tuning to a new Live stream, pausing it to enter RB Playback for the new stream's content, then initiating Rewind (`streamStateSuite.REVERSE`), verifying speed change, and detecting Beginning-Of-File (BOF).

The test assumes the availability of speed constants like `streamStateSuite.FORWARD`, `streamStateSuite.FASTFORWARD`, and `streamStateSuite.REVERSE`.

Test Steps and Expected Results
-------------------------------

.. list-table::
   :widths: 10 35 25 30
   :header-rows: 1

   *   - Use Case
       - Steps
       - Expected Stream State Transition
       - Description
   *   - **Initialization**
       -   - Register stream state, speed, and position listeners.
           - Create a service list for digital TV services (requires at least 2 services).
           - Tune to the first channel in the list.
           - Wait for the live stream to start (approx. 15 seconds).
           - Pause the live stream by setting its speed to 0 (this action initiates RB Playback).
           - Wait for RB Playback to start.
       - ``LIVE`` -> ``RB_PLAYBACK`` (speed 0)
       - Sets up the test environment, tunes to an initial channel, pauses the live stream to trigger RB Playback, which is the entry point for the first trick mode scenario.
   *   - **Use Case 1: RB Playback - Forward**
       -   - (RB Playback is active from Initialization, speed is 0)
           - Set stream speed to ``streamStateSuite.FORWARD``.
           - Verify ``streamSpeedChanged`` callback reports the speed as ``streamStateSuite.FORWARD``.
       - ``RB_PLAYBACK`` (speed 0) -> ``RB_PLAYBACK`` (speed ``streamStateSuite.FORWARD``)
       - Verifies that RB Playback can play forward at the specified speed. The test internally proceeds to set up for Use Case 2 by setting speed to 0 and then to ``streamStateSuite.FASTFORWARD``.
   *   - **Use Case 2: RB Playback - Fast Forward to EOF**
       -   - (Following Use Case 1, test internally sets RB Playback speed to 0, then to ``streamStateSuite.FASTFORWARD``).
           - Verify ``streamSpeedChanged`` callback reports the speed as ``streamStateSuite.FASTFORWARD``.
           - Wait for End-Of-File (EOF) notification via ``streamPositionChanged`` callback (origin ``StreamPositionOrigin.END``, offset 0).
           - Stop the stream.
       - ``RB_PLAYBACK`` (speed ``streamStateSuite.FORWARD``) -> ``RB_PLAYBACK`` (speed 0) -> ``RB_PLAYBACK`` (speed ``streamStateSuite.FASTFORWARD``) -> ``RB_PLAYBACK`` (at EOF) -> ``STOPPED``
       - Tests fast-forwarding in RB Playback, correct speed change reporting, detection of EOF, and subsequent stream stop.
   *   - **Use Case 3: RB Playback - Rewind to BOF**
       -   - (After Use Case 2, stream is ``STOPPED``).
           - Tune to a different channel (e.g., second channel in the list).
           - Wait for the new live stream to start.
           - (Live stream started on the new channel).
           - Set stream speed to ``streamStateSuite.REVERSE``. (This action implicitly pauses the live stream and initiates RB Playback on the new channel's content).
           - Verify ``streamSpeedChanged`` callback reports the speed as ``streamStateSuite.REVERSE``.
           - Wait for Beginning-Of-File (BOF) notification via ``streamPositionChanged`` callback (origin ``StreamPositionOrigin.BEGINING``, offset 0).
       - ``STOPPED`` -> ``LIVE`` (new channel) -> ``RB_PLAYBACK`` (new channel, speed ``streamStateSuite.REVERSE``) -> ``RB_PLAYBACK`` (at BOF)
       - Confirms that after a previous RB session, a new live stream can be started, put into RB Playback, and then rewound to the beginning of its buffer, with correct speed and BOF detection. The overall test passes upon successful BOF detection.
   *   - **Uninitialization**
       -   - Deregister stream state, speed, and position listeners.
           - Release resources (serviceSelector, streamManager, etc.).
       - N/A
       - Cleans up resources used by the test case and ensures the system is left in a stable state.

