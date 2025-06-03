.. _streamstaterbplaybackwithplaybackcases:

StreamStateRBplaybackWithPlaybackCases
========================================

Test Scope
----------

This test case focuses on verifying stream state transitions involving RB (Review Buffer) Playback and regular event Playback states. It covers various scenarios, including:

*   Transitioning from RB Playback to a new event Playback request, ensuring the latest request is honored.
*   Stopping the stream during a transition from RB Playback to event Playback.
*   Transitioning from RB Playback to event Playback, then stopping that Playback, and subsequently tuning to a new Live stream.
*   Stopping an active RB Playback session and then successfully initiating a new event Playback.
*   Successfully transitioning from RB Playback to an event Playback.

Test Steps and Expected Results
-------------------------------

.. list-table::
   :widths: 10 30 20 40
   :header-rows: 1

   *   - Use Case
       - Steps
       - Expected Stream State Transition
       - Description
   *   - **Initialization**
       -   - Register a stream state listener.
           - Create a service list for digital TV services (requires at least 2 services).
           - Tune to the first channel in the list.
           - Wait for the live stream to start.
           - Pause the live stream (this action initiates RB Playback, leading to the first test scenario).
       - ``LIVE`` -> ``RB_PLAYBACK``
       - Sets up the test environment, tunes to an initial channel, and then pauses the live stream to trigger RB Playback, which is the entry point for the first use case.
   *   - **Use Case 1**
       -   - (RB Playback is starting)
           - Retrieve a list of recorded XTV events (requires at least 2 events).
           - Request playback of the first XTV event.
           - Immediately request playback of the second XTV event.
       - ``RB_PLAYBACK`` -> ``PLAYBACK`` (of the second event)
       - Verifies that if a new playback request (for a second event) is made while another playback (for a first event) is being initiated from RB Playback, the latest playback request (second event) takes precedence and starts successfully.
   *   - **Use Case 2**
       -   - (After Use Case 1, tuned to a new channel, live stream paused, RB Playback is starting)
           - Retrieve a list of recorded XTV events (requires at least 1 event).
           - Request playback of the first XTV event.
           - Immediately request to stop the stream.
       - ``RB_PLAYBACK`` -> (``PLAYBACK``) -> ``STOPPED``
       - Verifies that a stop request issued shortly after a playback request (from RB Playback) is honored, and the stream transitions to a stopped state.
   *   - **Use Case 3**
       -   - (After Use Case 2, tuned to a new channel, live stream paused, RB Playback is starting)
           - Retrieve a list of recorded XTV events (requires at least 1 event).
           - Request playback of the first XTV event.
           - When event playback starts, stop the playback stream.
           - When event playback is stopped, tune to a different live channel.
       - ``RB_PLAYBACK`` -> ``PLAYBACK`` -> ``STOPPED`` -> ``LIVE``
       - Confirms that after initiating event playback from RB Playback, stopping that event playback, a subsequent tune to a new live channel is successful.
   *   - **Use Case 4**
       -   - (After Use Case 3, tuned to a new channel, live stream paused, RB Playback is starting)
           - Stop the RB Playback stream.
           - When RB Playback is stopped, retrieve the list of recorded XTV events (requires at least 1 event).
           - Request playback of the first XTV event from the list.
       - ``RB_PLAYBACK`` -> ``STOPPED`` -> ``PLAYBACK``
       - Tests that after explicitly stopping an RB Playback session (transitioning to a 'none' or idle state), a new event playback request can be successfully initiated.
   *   - **Use Case 5**
       -   - (After Use Case 4, tuned to a new channel, live stream paused, RB Playback is starting)
           - Retrieve a list of recorded XTV events (requires at least 1 event).
           - Request playback of the first XTV event.
       - ``RB_PLAYBACK`` -> ``PLAYBACK``
       - Verifies a direct and successful transition from an active RB Playback state to playing a recorded event.
   *   - **Uninitialization**
       -   - Deregister the stream state listener.
           - Release resources (serviceSelector, streamManager, etc.).
       -
       - Cleans up resources used by the test case and ensures the system is left in a stable state.

