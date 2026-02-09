========================================
TC-016: S21_T16_EPOnFactoryReset
========================================

Scope
=====

Validates that entry point values are correctly reset to predefined defaults after a factory reset (NVRAM clear). The test performs a factory reset operation and validates that the resulting entry point configuration matches the expected defaults defined in CLIENT_DEFAULT_SATELLITE_TUNING_DATA from client.h.

Test Use Cases
==============

* Perform factory reset using PersistentStoreManager
* Validate default entry point index matches CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX
* Validate each entry point's key satellite tuning parameters (frequency, symbol rate, FEC inner)
* Ensure factory reset properly initializes all entry point data structures

Test Steps
==========

1. Initialize required managers (SystemManager, PersistentStoreManager, TransportStreamManager, TimerManager)
2. Load expected entry point defaults from droid.cfg [EP_FACTORY_RESET_DEFAULTS] section
3. Perform factory reset by calling resetSettings() with NV_ALL_ITEM
4. Wait for post-reset delay (configurable, default 5000ms) to allow system stabilization
5. Retrieve actual entry point count from TransportStreamList
6. Validate default entry point index from NVRAM matches expected value
7. For each entry point, validate the following key tuning parameters:
   
   * Frequency (in Hz)
   * Symbol rate (in symbols/sec)
   * FEC inner code rate

8. Compare each actual value against expected defaults from CLIENT_DEFAULT_SATELLITE_TUNING_DATA
9. Log detailed validation results for each entry point parameter
10. Set overall test result based on validation outcome

Pass Criteria
=============

.. note::
   * Factory reset completes successfully without exceptions
   * Number of entry points matches expected count from configuration
   * Default entry point index matches CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX
   * All validated entry point tuning parameters match CLIENT_DEFAULT_SATELLITE_TUNING_DATA values:
     
     * Frequency values match expected defaults
     * Symbol rate values match expected defaults
     * FEC inner values match expected defaults
   
   * No critical exceptions during test execution
   * Resources cleaned up properly in unInit()

Fail Criteria
=============

.. warning::
   * Factory reset operation fails
   * Required configuration keys missing from droid.cfg
   * Number of entry points does not match expected count
   * Default entry point index does not match expected value
   * Any validated entry point tuning parameter does not match expected default:
     
     * Frequency mismatch
     * Symbol rate mismatch
     * FEC inner mismatch
   
   * Critical exceptions during initialization or execution
   * Resources not released properly
