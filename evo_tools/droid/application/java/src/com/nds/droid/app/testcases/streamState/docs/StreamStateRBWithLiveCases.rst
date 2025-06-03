.. _streamstaterbplaybackcases:

StreamStateRBplaybackCases
==========================

Test Scope
----------

This test case focuses on verifying the stream state transitions during RB playback scenarios. It covers various use cases, including:

*   During RBPlayback - none transition, new live request.
*   During RBPlayback - Live transition, new playback request.
*   During RBPlayback - Live transition, stop request.
*   During RBPlayback - Live transition, new live requested multiple times.
*   During RBPlayback - Same Live (Catchup Live), ensuring the same live begins.
*   During RBPlayback - new Live, ensuring the new live begins.

Test Steps and Expected Results
-------------------------------

.. list-table::
   :widths: 10 20 20 50
   :header-rows: 1

   *   - Use Case
       - Steps
       - Expected Stream State
       - Description
   *   - **Initialization**
       -   - Register a stream state listener.
           - Create a service list for digital TV services.
           - Tune to the first channel in the list.
       -
       - Sets up the test environment by registering a listener, creating a service list, and tuning to an initial channel.
   *   - **Use Case 1**
       -   - Start RB playback.
           - Stop the RB playback stream.
           - Tune to a different channel.
       - RB_PLAYBACK -> STOPPED -> LIVE
       - Verifies that stopping RB playback and tuning to a new channel results in a transition to the stopped state followed by successful tuning to the new live channel.
   *   - **Use Case 2**
       -   - Start RB playback.
           - Pause the current stream.
           - Retrieve a list of recorded XTV events.
           - Select the first event from the list.
           - Tune to a different channel.
           - Initiate playback of the selected XTV event.
       - RB_PLAYBACK -> LIVE -> PLAYBACK
       - Checks if pausing RB playback, tuning to a new channel, and then starting playback of a recorded event leads to the correct state transitions and successful playback.
   *   - **Use Case 3**
       -   - Start RB playback.
           - Pause the current stream.
           - Tune to a different channel.
           - Stop the current stream.
       - RB_PLAYBACK -> LIVE -> STOPPED
       - Confirms that pausing RB playback, tuning to a new channel, and stopping the stream results in a transition to the live state before successfully stopping the stream.
   *   - **Use Case 4**
       -   - Start RB playback.
           - Pause the current stream.
           - Tune to a different channel.
           - Tune to another different channel.
       - RB_PLAYBACK -> LIVE
       - Tests the scenario where multiple tune requests are made after pausing RB playback, ensuring the stream transitions to live and tunes to the last requested channel.
   *   - **Use Case 5**
       -   - Start RB playback.
           - Pause the current stream.
           - Initiate a "catch up live" request.
       - RB_PLAYBACK -> LIVE
       - Verifies that initiating a "catch up live" request from RB playback correctly transitions the stream and resumes live playback on the same channel.
   *   - **Use Case 6**
       -   - Start RB playback.
           - Pause the current stream.
           - Tune to a different channel.
       - RB_PLAYBACK -> LIVE
       - Checks if tuning to a new channel after pausing RB playback results in a transition to the live state and successful tuning to the new channel.
   *   - **Uninitialization**
       -   - Stop the current stream.
           - Deregister the stream state listener.
           - Release resources.
       -
       - Cleans up resources and ensures the system is left in a stable state after the test cases.