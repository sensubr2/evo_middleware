Test Cases for StreamState Test Suite
======================================

This document outlines the test cases derived from the following Java files: `StreamStateTestCase1.java`, `StreamStateTestCase2.java`, `StreamStateTestCase3.java`, `StreamStateTestCase4.java`, `StreamStateTestCase5.java`, `StreamStateTestCase6.java`, `StreamStateTestCase7.java`, `StreamStateTestCase8.java`, and `StreamStateTestCase42.java`. It draws inspiration from the structure and style of the `liveView.rst` document. This document provides a comprehensive overview of the test scenarios and their expected behavior.

.. note::
   This page covers ``StreamStateTestCase1.java`` through ``StreamStateTestCase8.java`` and ``StreamStateTestCase42.java``. For RB playback and transition scenarios, see the `Related Test Case Documents`_ section below. Other ``StreamStateTestCase*.java`` variants in this suite remain undocumented and will be addressed in future updates.

Related Test Case Documents
---------------------------

- `StreamStateRBWithLiveCases.rst <StreamStateRBWithLiveCases.rst>`_
- `StreamStateRBWithPlaybackCases.rst <StreamStateRBWithPlaybackCases.rst>`_
- `StreamStateRBWithTrickmodeCases.rst <StreamStateRBWithTrickmodeCases.rst>`_
- `StreamStateRBplaybackCases.rst <StreamStateRBplaybackCases.rst>`_

Test Cases for StreamStateTestCase1.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available. Recorded events must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to playback and live tuning.
     - All services must be available. Recorded events must be available.
   * - 3
     - **Execute - Playback Start**
     - Start playback of the first recorded event.
     - All services must be available. Recorded events must be available.
   * - 4
     - **Execute - Tune to Live**
     - Tune to a live service after starting playback.
     - All services must be available. Recorded events must be available.
   * - 5
     - **Stream Started - Live**
     - Verify that `STREAM_STARTED` is received for a live stream after tuning, and that the tuned channel number matches the expected channel number. Verify `setResult(PASS)` is called.
     - All services must be available. Recorded events must be available.
   * - 6
     - **Stream Not Started - Live**
     - Verify that `setResult(FAIL)` is called if the tuned channel number does not match the expected channel number.
     - All services must be available. Recorded events must be available.
   * - 7
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with playback and live tuning.
     - All services must be available. Recorded events must be available.
   * - 8
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available. Recorded events must be available.
   * - 9
     - **Exceptions**
     - Verify that `InvalidParameterException`, `BookingException`, `StreamException`, `IllegalArgumentException`, `ServiceNotFoundException`, `InvalidLocatorException`, `FeatureNotSupportedException`, `InvalidServiceFilterException` are caught.
     - All services must be available. Recorded events must be available.
   * - 10
     - **Empty Recorded Event List**
     - Verify that if the recorded event list is empty, the test logs a message and returns.
     - All services must be available.
   * - 11
     - **Empty Service List**
     - Verify that if the service list is empty, the test logs a message and returns.
     - Recorded events must be available.

Test Cases for StreamStateTestCase2.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available. Recorded events must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to playback, stream stop and live tuning.
     - All services must be available. Recorded events must be available.
   * - 3
     - **Execute - Playback Start**
     - Start playback of the first recorded event.
     - All services must be available. Recorded events must be available.
   * - 4
     - **Execute - Stop Stream**
     - Stop the playback stream.
     - All services must be available. Recorded events must be available.
   * - 5
     - **Execute - Tune to Live**
     - Tune to a live service after stopping playback.
     - All services must be available. Recorded events must be available.
   * - 6
     - **Stream Started - Live**
     - Verify that `STREAM_STARTED` is received for a live stream after tuning, and that the tuned channel number matches the expected channel number. Verify `setResult(PASS)` is called.
     - All services must be available. Recorded events must be available.
   * - 7
     - **Stream Not Started - Live**
     - Verify that `setResult(FAIL)` is called if the tuned channel number does not match the expected channel number.
     - All services must be available. Recorded events must be available.
   * - 8
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with playback, stream stop and live tuning.
     - All services must be available. Recorded events must be available.
   * - 9
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available. Recorded events must be available.
   * - 10
     - **Exceptions**
     - Verify that `InvalidParameterException`, `BookingException`, `StreamException`, `IllegalArgumentException`, `ServiceNotFoundException`, `InvalidLocatorException`, `FeatureNotSupportedException`, `InvalidServiceFilterException` are caught.
     - All services must be available. Recorded events must be available.
   * - 11
     - **Empty Recorded Event List**
     - Verify that if the recorded event list is empty, the test logs a message and returns.
     - All services must be available.
   * - 12
     - **Empty Service List**
     - Verify that if the service list is empty, the test logs a message and returns.
     - Recorded events must be available.

Test Cases for StreamStateTestCase3.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available. Recorded events must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to playback.
     - All services must be available. Recorded events must be available.
   * - 3
     - **Execute - Playback Start A**
     - Start playback of the first recorded event.
     - All services must be available. Recorded events must be available.
   * - 4
     - **Execute - Playback Start B**
     - Start playback of the second recorded event after starting playback A.
     - All services must be available. Recorded events must be available.
   * - 5
     - **Stream Started - Playback B**
     - Verify that `STREAM_STARTED` is received for playback B, and that the current event ID matches the expected event ID. Verify `setResult(PASS)` is called.
     - All services must be available. Recorded events must be available.
   * - 6
     - **Stream Not Started - Playback B**
     - Verify that `setResult(FAIL)` is called if the current event ID does not match the expected event ID.
     - All services must be available. Recorded events must be available.
   * - 7
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with playback.
     - All services must be available. Recorded events must be available.
   * - 8
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available. Recorded events must be available.
   * - 9
     - **Exceptions**
     - Verify that `InvalidParameterException`, `BookingException`, `StreamException`, `IllegalArgumentException`, `FeatureNotSupportedException` are caught.
     - All services must be available. Recorded events must be available.
   * - 10
     - **Empty Recorded Event List**
     - Verify that if the recorded event list has less than 2 events, the test logs a message and returns.
     - All services must be available.

Test Cases for StreamStateTestCase4.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available. Recorded events must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to live tuning and playback.
     - All services must be available. Recorded events must be available.
   * - 3
     - **Execute - Tune to Live**
     - Tune to a live service.
     - All services must be available. Recorded events must be available.
   * - 4
     - **Execute - Playback Start**
     - Start playback of the first recorded event after tuning to live.
     - All services must be available. Recorded events must be available.
   * - 5
     - **Stream Started - Playback**
     - Verify that `STREAM_STARTED` is received for playback, and that the current event ID matches the expected event ID. Verify `setResult(PASS)` is called.
     - All services must be available. Recorded events must be available.
   * - 6
     - **Stream Not Started - Playback**
     - Verify that `setResult(FAIL)` is called if the current event ID does not match the expected event ID.
     - All services must be available. Recorded events must be available.
   * - 7
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with live tuning and playback.
     - All services must be available. Recorded events must be available.
   * - 8
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available. Recorded events must be available.
   * - 9
     - **Exceptions**
     - Verify that `InvalidParameterException`, `BookingException`, `StreamException`, `IllegalArgumentException`, `ServiceNotFoundException`, `InvalidLocatorException`, `FeatureNotSupportedException`, `InvalidServiceFilterException` are caught.
     - All services must be available. Recorded events must be available.
   * - 10
     - **Empty Recorded Event List**
     - Verify that if the recorded event list is empty, the test logs a message and returns.
     - All services must be available.
   * - 11
     - **Empty Service List**
     - Verify that if the service list is empty, the test logs a message and returns.
     - Recorded events must be available.

Test Cases for StreamStateTestCase5.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to live tuning.
     - All services must be available.
   * - 3
     - **Execute - Tune to Live A**
     - Tune to a live service (Live A).
     - All services must be available.
   * - 4
     - **Execute - Tune to Live B**
     - Tune to another live service (Live B) after tuning to Live A.
     - All services must be available.
   * - 5
     - **Stream Started - Live B**
     - Verify that `STREAM_STARTED` is received for Live B after tuning, and that the tuned channel number matches the expected channel number. Verify `setResult(PASS)` is called.
     - All services must be available.
   * - 6
     - **Stream Not Started - Live B**
     - Verify that `setResult(FAIL)` is called if the tuned channel number does not match the expected channel number.
     - All services must be available.
   * - 7
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with live tuning.
     - All services must be available.
   * - 8
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available.
   * - 9
     - **Exceptions**
     - Verify that `InvalidParameterException`, `StreamException`, `IllegalArgumentException`, `ServiceNotFoundException`, `InvalidLocatorException`, `FeatureNotSupportedException`, `InvalidServiceFilterException` are caught.
     - All services must be available.
   * - 10
     - **Empty Service List**
     - Verify that if the service list has less than 2 services, the test logs a message and returns.
     - All services must be available.

Test Cases for StreamStateTestCase6.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to live tuning.
     - All services must be available.
   * - 3
     - **Execute - Tune to Live**
     - Tune to a live service.
     - All services must be available.
   * - 4
     - **Execute - Stop Stream**
     - Stop the currently tuned stream.
     - All services must be available.
   * - 5
     - **Stream Stopped**
     - Verify that `STREAM_STOPPED` is received after stopping the stream. Verify `setResult(PASS)` is called.
     - All services must be available.
   * - 6
     - **Stream Not Stopped**
     - Verify that `setResult(FAIL)` is called if `STREAM_STOPPED` is not received.
     - All services must be available.
   * - 7
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with live tuning.
     - All services must be available.
   * - 8
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available.
   * - 9
     - **Exceptions**
     - Verify that `InvalidParameterException`, `StreamException`, `IllegalArgumentException`, `ServiceNotFoundException`, `InvalidLocatorException`, `FeatureNotSupportedException`, `InvalidServiceFilterException` are caught.
     - All services must be available.
   * - 10
     - **Empty Service List**
     - Verify that if the service list is empty, the test logs a message and returns.
     - All services must be available.

Test Cases for StreamStateTestCase7.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available. Recorded events must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to playback.
     - All services must be available. Recorded events must be available.
   * - 3
     - **Execute - Playback Start**
     - Start playback of the first recorded event.
     - All services must be available. Recorded events must be available.
   * - 4
     - **Stream Started - Playback**
     - Verify that `STREAM_STARTED` is received for a playback stream. Verify `setResult(PASS)` is called.
     - All services must be available. Recorded events must be available.
   * - 5
     - **Stream Not Started - Playback**
     - Verify that `setResult(FAIL)` is called if `STREAM_STARTED` is not received for playback.
     - All services must be available. Recorded events must be available.
   * - 6
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with playback.
     - All services must be available. Recorded events must be available.
   * - 7
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available. Recorded events must be available.
   * - 8
     - **Exceptions**
     - Verify that `InvalidParameterException`, `BookingException`, `StreamException`, `IllegalArgumentException`, `FeatureNotSupportedException` are caught.
     - All services must be available. Recorded events must be available.
   * - 9
     - **Empty Recorded Event List**
     - Verify that if the recorded event list is empty, the test logs a message and returns.
     - All services must be available.

Test Cases for StreamStateTestCase8.java
-----------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`. Confirm `StreamStateListener` registration. Check if all streams are stopped.
     - All services must be available.
   * - 2
     - **Execute - Stream Stopped**
     - Verify that if all streams are stopped, the test proceeds to live tuning.
     - All services must be available.
   * - 3
     - **Execute - Tune to Live**
     - Tune to a live service.
     - All services must be available.
   * - 4
     - **Stream Started - Live**
     - Verify that `STREAM_STARTED` is received for a live stream after tuning. Verify `setResult(PASS)` is called.
     - All services must be available.
   * - 5
     - **Stream Not Started - Live**
     - Verify that `setResult(FAIL)` is called if `STREAM_STARTED` is not received.
     - All services must be available.
   * - 6
     - **Execute - Stream Not Stopped**
     - Verify that if streams are not stopped, the test logs a message and does not proceed with live tuning.
     - All services must be available.
   * - 7
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener` deregistration, and components set to `null`.
     - All services must be available.
   * - 8
     - **Exceptions**
     - Verify that `InvalidParameterException`, `StreamException`, `IllegalArgumentException`, `ServiceNotFoundException`, `InvalidLocatorException`, `FeatureNotSupportedException`, `InvalidServiceFilterException` are caught.
     - All services must be available.
   * - 9
     - **Empty Service List**
     - Verify that if the service list is empty, the test logs a message and returns.
     - All services must be available.

Test Cases for StreamStateTestCase42.java
------------------------------------------

.. list-table::
   :widths: 5 25 40 30
   :header-rows: 1
   :class: border-table

   * - Test #
     - Test Case
     - Test Scope
     - Test Data
   * - 1
     - **Initialization (`init`)**
     - Verify the correct initialization of `streamManager`, `XTVManager`. Confirm `StreamStateListener`, `StreamSpeedListener`, `StreamPositionListener` registration. Check if all streams are stopped or start playback if all stream are stopped.
     - All services must be available. Recorded events must be available.
   * - 2
     - **Execute - Playback Start**
     - Start playback of the first recorded event if stream is stopped.
     - All services must be available. Recorded events must be available.
   * - 3
     - **Execute - Rewind**
     - Set the stream speed to rewind (`REWIND`).
     - All services must be available. Recorded events must be available.
   * - 4
     - **Stream Speed Changed**
     - Verify that `streamSpeedChanged` is called with the correct speed.
     - All services must be available. Recorded events must be available.
   * - 5
     - **Stream Position Changed - BOF**
     - Verify that `streamPositionChanged` is called when the stream reaches the beginning of the file (BOF). Verify `setResult(PASS)` is called.
     - All services must be available. Recorded events must be available.
   * - 6
     - **Stream Position Not Changed - BOF**
     - Verify that `setResult(FAIL)` is called if the stream does not reach the beginning of the file.
     - All services must be available. Recorded events must be available.
   * - 7
     - **Uninitialization (`unInit`)**
     - Verify `StreamStateListener`, `StreamSpeedListener`, `StreamPositionListener` deregistration, and components set to `null`.
     - All services must be available. Recorded events must be available.
   * - 8
     - **Exceptions**
     - Verify that `InvalidParameterException`, `BookingException`, `StreamException`, `IllegalArgumentException`, `FeatureNotSupportedException` are caught.
     - All services must be available. Recorded events must be available.
   * - 9
     - **Empty Recorded Event List**
     - Verify that if the recorded event list has less than 2 events, the test returns false.
     - All services must be available.
