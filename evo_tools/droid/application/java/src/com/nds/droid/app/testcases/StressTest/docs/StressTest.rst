========================================
StressTest Test Cases
========================================

.. contents:: Table of Contents
   :depth: 3
   :local:

1. Overview
===========

This document describes the StressTest module test cases with structured details for scope, use cases, steps, and criteria.

2. Test Suite Details
======================

Test Suite Overview
--------------------

Comprehensive test suite for stress testing functionality covering rapid channel switching (zapping) and favorite channel zapping to validate system stability under intensive load conditions.

Suite Configuration
--------------------

+-------------------+-------------------------+------------------------------------------------------------------+
| Parameter         | Value                   | Description                                                      |
+===================+=========================+==================================================================+
| Suite Title       | StressTestSuite         |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Suite Number      | 100                     |                                                                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Configuration File| droid.cfg               | Contains wait times and service parameters                      |
+-------------------+-------------------------+------------------------------------------------------------------+
| Service Types     | All DVB Service Types   | SD Clear, HD Clear, SD Scrambled, HD Scrambled                 |
+-------------------+-------------------------+------------------------------------------------------------------+
| Timer Control     | Enabled                 | Automated timing control for channel switching                  |
+-------------------+-------------------------+------------------------------------------------------------------+
| Memory Management | Comprehensive           | Proper cleanup and memory leak prevention                       |
+-------------------+-------------------------+------------------------------------------------------------------+
| Test Iterations   | Configurable            | Multiple iterations to stress test the system                   |
+-------------------+-------------------------+------------------------------------------------------------------+

3. Test Cases Summary
=====================

+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| Test Case Name                                                | File Name                                        | Description                                                   |
+===============================================================+==================================================+===============================================================+
| TC-001: S100_T01_ChannelZapTest                              | S100_T01_ChannelZapTest.java                    | Rapid channel switching across all available services.       |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-002: S100_T02_FavouriteZapTest                            | S100_T02_FavouriteZapTest.java                  | Stress test favorite channel zapping functionality.          |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-003: S100_T03_GuideNavigationTest                         | S100_T03_GuideNavigationTest.java               | Stress test EPG guide navigation and grid data retrieval.    |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-004: S100_T04_VolumeIncreaseDecreaseTest                  | S100_T04_VolumeIncreaseDecreaseTest.java        | Volume control stress test with increase/decrease cycles.    |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-005: S100_T05_StandbyTest                                 | S100_T05_StandbyTest.java                       | Standby transition test with service recovery validation.    |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+
| TC-006: S100_T06_LiveView_SD_CL                              | S100_T06_LiveView_SD_CL.java                    | Live viewing stress test for SD Clear services.             |
+---------------------------------------------------------------+--------------------------------------------------+---------------------------------------------------------------+

4. Detailed Test Cases
======================

4.1 TC-001: S100_T01_ChannelZapTest
------------------------------------

Scope
~~~~~

Perform continuous channel zapping operations across multiple DVB services to validate system stability and performance under stress conditions.

Test Use Cases
~~~~~~~~~~~~~~

* Configure stress test parameters from droid.cfg
* Create service list with all DVB service types
* Perform iterative channel tuning operations
* Monitor stream state changes and validate successful tuning
* Measure and track tuning performance metrics

Test Steps
~~~~~~~~~~

1. Initialize StreamManager and register stream state listener
2. Read configuration parameters from [STRESS_TEST_TUNE] section:
   - CHANNEL_ZAP_ITERATION_COUNT
   - CHANNEL_NUMBER_COUNT  
   - CHANNEL_ZAP_WAIT_TIME
   - SERVICE_NUMBER configurations (SD_CL, HD_CL, SD_SC, HD_SC)
3. Create service list using DVBServiceFilter.SVC_TYPE_ALL_MASK
4. Validate configuration parameters and service availability
5. Calculate total target tune count (iterations × channel count)
6. Start iterative tuning process with first configured service
7. For each tune operation:
   - Tune to next service in configured sequence
   - Wait for STREAM_STARTED state notification
   - Apply configured wait time before next tune
   - Increment tune counter and proceed to next service
8. Continue until target tune count is reached
9. Validate all tuning operations completed successfully

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * All configured services successfully tuned
   * Target tune count reached without errors
   * Stream state changes received for all tune operations
   * No service exceptions or invalid locator errors
   * Proper cleanup and resource deallocation completed

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Service list creation fails or returns empty
   * Invalid configuration parameters detected
   * Service tuning exceptions occur repeatedly
   * Target tune count not achieved within timeout
   * Stream state notifications not received
   * Memory leaks or improper resource cleanup detected

Configuration Parameters
~~~~~~~~~~~~~~~~~~~~~~~~

The test reads the following parameters from droid.cfg [STRESS_TEST_TUNE] section:

* **CHANNEL_ZAP_ITERATION_COUNT**: Number of complete iterations through all configured services
* **CHANNEL_NUMBER_COUNT**: Total number of different services to test (max 100)
* **CHANNEL_ZAP_WAIT_TIME**: Wait time in milliseconds between tune operations (default 5000ms)
* **SERVICE_NUMBER_X_SD_CL**: Service numbers for SD Clear services
* **SERVICE_NUMBER_X_HD_CL**: Service numbers for HD Clear services  
* **SERVICE_NUMBER_X_SD_SC**: Service numbers for SD Scrambled services
* **SERVICE_NUMBER_X_HD_SC**: Service numbers for HD Scrambled services

Service Selection Priority
~~~~~~~~~~~~~~~~~~~~~~~~~~

The test attempts to read service numbers in the following priority order:
1. SD Clear services (*_SD_CL)
2. HD Clear services (*_HD_CL)
3. SD Scrambled services (*_SD_SC)
4. HD Scrambled services (*_HD_SC)

Performance Metrics
~~~~~~~~~~~~~~~~~~~

* Total tune operations completed
* Average tuning time per service
* Success rate of tuning operations
* Stream state notification response time
* Resource utilization during stress operations

4.2 TC-002: S100_T02_FavouriteZapTest
-------------------------------------

Scope
~~~~~

Stress test favorite channel zapping functionality by rapidly switching between favorite channels.

Test Use Cases
~~~~~~~~~~~~~~

* Favorite service list creation
* Rapid favorite channel switching
* User profile management
* Service locator validation
* Stream monitoring

Test Steps
~~~~~~~~~~

1. Read configuration parameters from droid.cfg [STRESS_TEST_FAVOURITE_ZAP] section
2. Remove all existing favorite services
3. Create service list and add configured services as favorites
4. Initialize StreamManager and register listeners
5. Start rapid switching between favorite channels
6. Monitor stream state changes and validate tuning
7. Continue iterations based on configuration
8. Validate completion and cleanup resources

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * Favorite service list created successfully
   * All configured iterations completed
   * No memory leaks detected
   * Stream state changes properly handled
   * Favorite channels tune successfully
   * User profile operations successful

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Favorite service list creation fails
   * Channel tuning failures exceed threshold
   * Memory leaks detected during cleanup
   * User profile operations fail
   * Stream exceptions not handled properly
   * Service locator errors occur

4.3 TC-003: S100_T03_GuideNavigationTest
----------------------------------------

Scope
~~~~~

Perform continuous EPG guide navigation operations to stress test grid data retrieval, SI query processing, and event list management across multiple days and services.

Test Use Cases
~~~~~~~~~~~~~~

* EPG grid data retrieval and validation
* Multi-day guide navigation (up to 7 days)
* SI query management with asynchronous callbacks
* Service filter configuration and memory management
* Event list processing and validation
* Timer-based iteration control with configurable intervals

Test Steps
~~~~~~~~~~

1. Initialize SIManager and register SI query listener
2. Read configuration parameters from [STRESS_TEST_GUIDE_NAVIGATION] section:
   - GUIDE_NAVIGATION_ITERATION_COUNT
   - GUIDE_NAVIGATION_EACH_ITERATION_SECS
   - GUIDE_NAVIGATION_DAYS
   - GUIDE_SERVICE_NUMBER
   - GUIDE_SI_DATA_COLLECTION_DURATION_MINS
   - GUIDE_GRID_WINDOW_SERVICE_LIST_SIZE
3. Create service list using DVBServiceFilter.SVC_TYPE_ALL_MASK
4. Tune to initial configured service for guide data collection
5. Wait for configurable duration for stream establishment and SI data availability
6. Start iterative guide navigation process:
   - Set time range filters based on current day index (0-7 days)
   - Configure service filters for configurable channel range (default 5 channels)
   - Create composite service filter with proper cleanup
   - Generate EPG service list from service factory
   - Set grid query filter with event and service parameters
   - Send SI query request to SIManager
   - Process query response (synchronous or asynchronous callback)
   - Validate grid data and event lists for each service (fail test if no events found in any service)
   - Increment day index and iteration counter
   - Schedule next iteration with configured delay
7. Continue until target iteration count reached
8. Log comprehensive test execution timing and validate completion

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * All configured iterations completed successfully
   * Grid data retrieved for all requested time ranges
   * Event lists populated for available services
   * SI query responses processed without errors
   * Memory management with proper filter cleanup
   * Timer operations executed within expected timeframes
   * No resource leaks in EPG service lists or filters

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Service list creation fails or returns empty
   * Initial service tuning fails
   * SI query operations fail repeatedly
   * Grid data retrieval exceptions exceed threshold
   * Memory leaks in service filters or EPG lists
   * Timer operations fail or timeout
   * Array bounds exceptions in day range access
   * Invalid channel numbers or service parameters

Configuration Parameters
~~~~~~~~~~~~~~~~~~~~~~~~

The test reads the following parameters from droid.cfg [STRESS_TEST_GUIDE_NAVIGATION] section:

* **GUIDE_NAVIGATION_ITERATION_COUNT**: Number of complete guide navigation iterations to perform
* **GUIDE_NAVIGATION_EACH_ITERATION_SECS**: Wait time in seconds between each iteration (converted to milliseconds)
* **GUIDE_NAVIGATION_DAYS**: Number of days to navigate in the guide (1-7 days, maps to DAY_TIME_RANGE array)
* **GUIDE_SERVICE_NUMBER**: Initial service number to tune for guide data collection
* **GUIDE_SI_DATA_COLLECTION_DURATION_MINS**: Duration in minutes to wait for SI data collection after tuning (default 5 minutes)
* **GUIDE_GRID_WINDOW_SERVICE_LIST_SIZE**: Number of consecutive services to query in grid window (default 5 services)

Time Range Configuration
~~~~~~~~~~~~~~~~~~~~~~~~

The test uses a predefined DAY_TIME_RANGE array for multi-day navigation:

* **Day 0**: Current day (0 seconds offset)
* **Day 1**: Next day (86400 seconds = 24 hours)
* **Day 2**: Day after next (172800 seconds = 48 hours)
* **Day 3-7**: Additional days up to 7 days (604800 seconds = 1 week)

Guide Navigation Logic
~~~~~~~~~~~~~~~~~~~~~~

* **Channel Range**: Queries configurable number of consecutive channels (default 5) starting from current tuned channel
* **Day Cycling**: Iterates through configured days, resets to day 0 when limit reached
* **Asynchronous Processing**: Handles both immediate (OK) and pending SI query responses
* **Memory Management**: Clears composite filters and destroys EPG service lists between iterations
* **Error Handling**: Immediate test failure on critical errors (no event data found in any service, query failures, exceptions)
* **Test Timing**: High-precision execution time tracking from init to unInit with detailed logging using EPGTime.getOSTicks()

Performance Metrics
~~~~~~~~~~~~~~~~~~~

* Total guide navigation iterations completed
* SI query response times (synchronous vs asynchronous)
* Grid data retrieval success rate
* Event list population statistics per service
* Memory utilization during EPG operations
* Test execution timing with OS tick measurements and precise duration calculation
* Timer accuracy and scheduling performance
* Configuration parameter validation and defaults usage

4.4 TC-004: S100_T04_VolumeIncreaseDecreaseTest
-----------------------------------------------

Scope
~~~~~

Perform continuous volume increase and decrease operations to stress test audio volume control functionality and validate system stability under intensive volume manipulation cycles.

Test Use Cases
~~~~~~~~~~~~~~

* Configure volume stress test parameters from droid.cfg
* Establish stable service tuning for audio testing
* Perform iterative volume increase/decrease cycles
* Monitor volume level changes and system response
* Validate volume bounds (minimum and maximum levels)
* Test volume control under continuous manipulation stress
* Verify audio system stability throughout test duration

Test Steps
~~~~~~~~~~

1. Initialize StreamManager, SystemManager and AudioManager instances
2. Read configuration parameters from [STRESS_TEST_VOLUME] section:
   - VOLUME_TEST_ITERATION_COUNT
   - VOLUME_CHANGE_WAIT_TIME_MS
   - VOLUME_INCREMENT_STEP
   - SERVICE_NUMBER_FOR_VOLUME_TEST
   - VOLUME_MIN_LEVEL
   - VOLUME_MAX_LEVEL
3. Validate configuration parameters and volume level ranges
4. Ensure STB is in OPERATING_MODE_NORMAL before proceeding
5. Tune to configured service for audio testing
6. Get initial volume level and store as baseline
7. Start iterative volume manipulation process:
   - Increase volume by configured step increment
   - Verify volume level change successful
   - Apply configured wait time between operations
   - Continue until maximum volume reached
   - Decrease volume by configured step decrement
   - Verify volume level change successful
   - Apply configured wait time between operations
   - Continue until minimum volume reached
   - Increment iteration counter
8. Repeat volume cycles until target iteration count reached
9. Restore original volume level and validate completion

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * All configured volume iterations completed successfully
   * Volume levels change correctly within defined bounds
   * Volume increase/decrease operations respond within expected timeframes
   * Audio system remains stable throughout stress cycles
   * Volume bounds (min/max) respected and enforced
   * Original volume level successfully restored
   * No audio exceptions or system instability detected

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Invalid volume configuration parameters detected
   * Service tuning fails for audio testing
   * Volume level changes fail or timeout
   * Volume bounds exceeded or not enforced
   * Audio system exceptions during volume operations
   * Volume restoration fails at test completion
   * System instability or audio artifacts detected
   * Target iteration count not achieved within timeout

Configuration Parameters
~~~~~~~~~~~~~~~~~~~~~~~~

The test reads the following parameters from droid.cfg [STRESS_TEST_VOLUME] section:

* **VOLUME_TEST_ITERATION_COUNT**: Number of complete volume increase/decrease cycles to perform
* **VOLUME_CHANGE_WAIT_TIME_MS**: Wait time in milliseconds between volume change operations (default 100ms)
* **VOLUME_INCREMENT_STEP**: Volume level step size for increase/decrease operations (default 5 levels)
* **SERVICE_NUMBER_FOR_VOLUME_TEST**: Service number to tune for volume testing (SD Clear preferred)
* **VOLUME_MIN_LEVEL**: Minimum volume level boundary (default 0)
* **VOLUME_MAX_LEVEL**: Maximum volume level boundary (default 100)

Volume Control Logic
~~~~~~~~~~~~~~~~~~~~

* **Initialization**: Get current volume level as baseline for restoration
* **Increase Phase**: Increment volume by step size until maximum level reached
* **Decrease Phase**: Decrement volume by step size until minimum level reached
* **Cycle Control**: Repeat increase/decrease cycles for configured iterations
* **Bounds Checking**: Validate volume levels remain within min/max boundaries
* **Timing Control**: Apply configurable wait time between each volume operation
* **Restoration**: Return to original volume level upon test completion

Performance Metrics
~~~~~~~~~~~~~~~~~~~

* Total volume operations completed (increases + decreases)
* Average volume change response time
* Volume level accuracy and bounds compliance
* Audio system stability under continuous manipulation
* Iteration cycle completion rate
* Volume restoration accuracy

4.5 TC-005: S100_T05_StandbyTest
--------------------------------

Scope
~~~~~

Perform standby transition test on a configured service to validate system behavior during standby mode transitions and service recovery operations.

Test Use Cases
~~~~~~~~~~~~~~

* Configure standby test parameters from droid.cfg
* Ensure STB is in normal operating mode
* Tune to configured service and verify stream establishment
* Transition to standby mode after configurable wait time
* Remain in standby mode for configurable duration
* Transition back to normal mode and verify service recovery
* Validate service number consistency after standby cycle

Test Steps
~~~~~~~~~~

1. Initialize StreamManager, SystemManager and register stream state listener
2. Read configuration parameters from [STRESS_TEST_STANDBY] section:
   - CHANNEL_NUMBER_COUNT
   - BEFORE_STANDBY_WAIT_TIME_MINS
   - STANDBY_WAIT_TIME_MINS
   - SERVICE_NUMBER_1_SD_CL
3. Validate configuration parameters and service number range
4. Ensure STB is in OPERATING_MODE_NORMAL before proceeding
5. Tune to configured service and wait for STREAM_STARTED notification
6. Start before-standby timer with configurable wait time
7. Upon before-standby timer expiry:
   - Stop current stream if active
   - Transition STB to OPERATING_MODE_STANDBY
   - Verify standby mode transition successful
   - Start standby duration timer
8. Upon standby timer expiry:
   - Transition STB back to OPERATING_MODE_NORMAL
   - Tune back to the configured service
   - Verify service number matches original configuration
9. Validate successful completion and cleanup resources

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * STB successfully transitions to standby mode
   * STB successfully returns to normal mode
   * Service tunes successfully after standby recovery
   * Service number verified to match original configuration
   * All timer operations execute within expected timeframes
   * Stream state notifications received for all operations
   * Proper cleanup and resource deallocation completed

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Invalid service number configuration detected
   * STB mode transitions fail (normal to standby or standby to normal)
   * Service tuning fails before or after standby
   * Service number mismatch after standby recovery
   * Timer operations fail or timeout
   * Stream state notifications not received
   * Exception during standby transition operations
   * Memory leaks or improper resource cleanup detected

Configuration Parameters
~~~~~~~~~~~~~~~~~~~~~~~~

The test reads the following parameters from droid.cfg [STRESS_TEST_STANDBY] section:

* **CHANNEL_NUMBER_COUNT**: Number of services configured (used for validation)
* **BEFORE_STANDBY_WAIT_TIME_MINS**: Wait time in minutes before initiating standby transition (default 1 minute)
* **STANDBY_WAIT_TIME_MINS**: Duration in minutes to remain in standby mode (default 5 minutes)
* **SERVICE_NUMBER_1_SD_CL**: Service number for SD Clear service to test standby functionality

Standby Transition Logic
~~~~~~~~~~~~~~~~~~~~~~~~

* **Initial State**: STB in OPERATING_MODE_NORMAL with active stream
* **Before Standby Phase**: Configurable wait time to establish stable streaming
* **Standby Transition**: Stop current stream and set STB to OPERATING_MODE_STANDBY
* **Standby Phase**: Remain in standby mode for configurable duration
* **Recovery Phase**: Return to OPERATING_MODE_NORMAL and re-tune to original service
* **Verification**: Confirm service number matches original configuration

Performance Metrics
~~~~~~~~~~~~~~~~~~~

* Standby transition time (normal to standby)
* Recovery transition time (standby to normal)
* Service re-tune time after standby recovery
* Timer accuracy for before-standby and standby durations
* Stream state notification response times

4.6 TC-006: S100_T06_LiveView_SD_CL
-----------------------------------

Scope
~~~~~

Perform live viewing stress test for SD Clear services to validate sustained streaming performance and system stability during extended viewing sessions.

Test Use Cases
~~~~~~~~~~~~~~

* Configure live viewing test parameters from droid.cfg
* Ensure STB is in normal operating mode
* Tune to configured SD Clear service
* Maintain live stream for configurable duration
* Monitor stream state and STB operating mode
* Verify service consistency throughout viewing session
* Validate system stability under extended streaming load

Test Steps
~~~~~~~~~~

1. Initialize StreamManager, SystemManager and register stream state listener
2. Read configuration parameters from [STRESS_TEST_LIVE_VIEWING_SD_CL] section:
   - CHANNEL_NUMBER_COUNT
   - LIVE_VIEWING_WAIT_TIME_MINS
   - SERVICE_NUMBER_1_SD_CL
3. Validate configuration parameters and service number range
4. Ensure STB is in OPERATING_MODE_NORMAL before proceeding
5. Tune to configured SD Clear service
6. Upon STREAM_STARTED notification:
   - Start live viewing timer with configurable duration
   - Monitor streaming stability
7. Upon live viewing timer expiry:
   - Verify STB remains in OPERATING_MODE_NORMAL
   - Verify current service matches configured service
   - Validate successful sustained streaming
8. Set test result based on verification outcome
9. Perform cleanup and resource deallocation

Pass Criteria
~~~~~~~~~~~~~

.. note::
   * STB remains in OPERATING_MODE_NORMAL throughout test
   * Service tunes successfully and maintains stream
   * Current service number matches configured service at timer expiry
   * Live viewing timer executes for full configured duration
   * Stream state remains stable during viewing session
   * No stream exceptions or interruptions occur
   * Proper cleanup and resource deallocation completed

Fail Criteria
~~~~~~~~~~~~~

.. warning::
   * Invalid service number configuration detected
   * STB mode changes from OPERATING_MODE_NORMAL during test
   * Service tuning fails initially
   * No active stream available at timer expiry
   * Service number mismatch at verification
   * Stream exceptions or interruptions during viewing
   * Timer operations fail or timeout
   * Memory leaks or improper resource cleanup detected

Configuration Parameters
~~~~~~~~~~~~~~~~~~~~~~~~

The test reads the following parameters from droid.cfg [STRESS_TEST_LIVE_VIEWING_SD_CL] section:

* **CHANNEL_NUMBER_COUNT**: Number of services configured (used for validation)
* **LIVE_VIEWING_WAIT_TIME_MINS**: Duration in minutes for sustained live viewing (default 5 minutes)
* **SERVICE_NUMBER_1_SD_CL**: Service number for SD Clear service to test live viewing functionality

Live Viewing Logic
~~~~~~~~~~~~~~~~~~

* **Initial Setup**: STB in OPERATING_MODE_NORMAL with stream manager initialization
* **Service Tuning**: Tune to configured SD Clear service and await stream establishment
* **Viewing Phase**: Maintain active stream for configurable duration with timer control
* **Monitoring**: Continuous verification of STB mode and stream state
* **Verification**: Final validation of service consistency and system stability
* **Single Timer**: One-shot timer execution to control viewing duration precisely

Performance Metrics
~~~~~~~~~~~~~~~~~~~

* Service tune time for SD Clear services
* Stream establishment time after tuning
* System stability during extended viewing sessions
* Timer accuracy for live viewing duration control
* Memory utilization during sustained streaming operations
