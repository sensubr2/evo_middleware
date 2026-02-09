/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Settings - Entry Points Factory Reset Validation
 *  File Name           :  S21_T16_EPOnFactoryReset.java
 *  Description         :  Validates entry point defaults after factory reset
 *  Author              :  L3 Test Framework
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.StringHelper;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.NvramItemType;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.appbase.InvalidParameterException;
import java.io.IOException;

/**
 * S21_T16_EPOnFactoryReset - Entry Points Factory Reset Validation Test
 * 
 * Test Objective:
 * Validates that factory reset correctly sets entry point defaults from
 * CLIENT_DEFAULT_SATELLITE_TUNING_DATA defined in client.h
 * 
 * Test Scope:
 * - Performs factory reset using PersistentStoreManager
 * - Validates default entry point index matches CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX
 * - Validates each entry point's satellite tuning data (frequency, symbol rate, etc.)
 * 
 * Prerequisites:
 * - System must be powered on and initialized
 * - NVRAM must be writable
 * - TransportStreamManager must be available
 * 
 * Configuration:
 * All entry point data is read from droid.cfg [EP_FACTORY_RESET_DEFAULTS] section
 * Values MUST match CLIENT_DEFAULT_SATELLITE_TUNING_DATA from client.h
 */
public class S21_T16_EPOnFactoryReset extends TestCase implements TimerListener {

    private static final String TEST_NAME = "S21_T16_EPOnFactoryReset";
    private static final String CONFIG_SECTION = "EP_FACTORY_RESET_DEFAULTS";
    
    // Managers
    private SystemManager systemManager = null;
    private PersistentStoreManager persistentStoreManager = null;
    private TransportStreamManager transportStreamManager = null;
    private TimerManager timerManager = null;
    
    // Expected default values from client.h (loaded from droid.cfg)
    private EntryPointDefaults expectedDefaults = null;
    
    // Validation state flags
    private boolean validationComplete = false;
    private boolean validationResult = false;
    
    /**
     * Container for expected entry point defaults from CLIENT_DEFAULT_SATELLITE_TUNING_DATA
     * These values are configured in droid.cfg [EP_FACTORY_RESET_DEFAULTS] section
     * Fields correspond to the validated subset of CLIENT_DEFAULT_SATELLITE_TUNING_DATA:
     * {frequency, symbol_rate, FEC_inner}
     */
    private static class EntryPointDefaults {
        // Default entry point index (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX)
        int defaultEntryPointIndex = 0;
        
        // Number of entry points to validate
        int numEntryPoints = 0;
        
        // Entry point tuning data arrays (indexed by entry point) - only validated parameters
        long[] frequency = null;           // In Hz (e.g., 0x01151000 = 18128000 Hz)
        long[] symbolRate = null;          // In symbols/sec (e.g., 0x327200 = 3306000)
        int[] fecInner = null;             // FEC code rate
        
        // Post-reset delay in milliseconds
        int postResetDelay = 5000;         // Default 5 second delay
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " ENTRY POINTS FACTORY RESET VALIDATION TEST");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Get SystemManager instance
            systemManager = SystemManager.getInstance();
            if (systemManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: SystemManager is null");
                setResult(FAIL);
                return false;
            }
            
            // Get PersistentStoreManager instance
            persistentStoreManager = PersistentStoreManager.getInstance();
            if (persistentStoreManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: PersistentStoreManager is null");
                setResult(FAIL);
                return false;
            }
            
            // Get TransportStreamManager instance
            transportStreamManager = TransportStreamManager.getInstance();
            if (transportStreamManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: TransportStreamManager is null");
                setResult(FAIL);
                return false;
            }
            
            // Get TimerManager instance and register listener
            timerManager = TimerManager.getInstace();
            if (timerManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: TimerManager is null");
                setResult(FAIL);
                return false;
            }
            timerManager.registerTimerListener(this);
            
            // Initialize expected defaults container
            expectedDefaults = new EntryPointDefaults();
            
            TestLog.debug(TEST_NAME + " Initialization completed");
            return true;
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception in init: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
    }
    
    /**
     * Load configuration from droid.cfg
     * Reads expected entry point defaults from CLIENT_DEFAULT_SATELLITE_TUNING_DATA (client.h)
     * These are the factory defaults that storage module sets during reset
     * @param numEntryPoints Number of entry points to load (determined from TransportStreamList size)
     */
    private boolean loadConfiguration(int numEntryPoints) {
        TestLog.debug(TEST_NAME + " Loading CLIENT_DEFAULT_SATELLITE_TUNING_DATA from droid.cfg [" + CONFIG_SECTION + "]");
        DroidConfig droidConfig = new DroidConfig();
        boolean configLoaded = false;
        
        try {
            int status = droidConfig.openDroidCfgFile();
            if (status != 0) {
                TestLog.debug(TEST_NAME + " ERROR: Failed to open droid.cfg, status=" + status);
                return false;
            }
            
            // Read MANDATORY defaults from CLIENT_DEFAULT_SATELLITE_TUNING_DATA in client.h
            // All values MUST be present in droid.cfg - missing values will fail the test
            
            // 1. Default Entry Point Index (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX)
            expectedDefaults.defaultEntryPointIndex = readConfigValue(droidConfig, "DEFAULT_ENTRY_POINT_INDEX");
            
            // 2. Set number of entry points from TransportStreamList size
            expectedDefaults.numEntryPoints = numEntryPoints;
            
            // Initialize arrays for entry point data (only validated parameters)
            expectedDefaults.frequency = new long[expectedDefaults.numEntryPoints];
            expectedDefaults.symbolRate = new long[expectedDefaults.numEntryPoints];
            expectedDefaults.fecInner = new int[expectedDefaults.numEntryPoints];
            
            // 3. Read each entry point's tuning data from array format
            // Format: {frequency, symbol_rate, FEC_inner}
            for (int i = 0; i < expectedDefaults.numEntryPoints; i++) {
                // Read entry point data array (e.g., "0x01151000,0x327200,2")
                String dataArrayStr = droidConfig.getString(CONFIG_SECTION, "EP_" + i + "_DATA");
                
                // Check if entry exists in droid.cfg
                if (dataArrayStr == null) {
                    TestLog.debug(TEST_NAME + " CRITICAL: EP_" + i + "_DATA not found in droid.cfg [" + CONFIG_SECTION + "]");
                    TestLog.debug(TEST_NAME + " CRITICAL: Expected " + expectedDefaults.numEntryPoints + " entry points but EP_" + i + "_DATA is missing");
                    TestLog.debug(TEST_NAME + " CRITICAL: All EP_0_DATA through EP_" + (expectedDefaults.numEntryPoints - 1) + "_DATA must be present");
                    return false;
                }
                
                // Parse the comma-separated hex values
                if (!parseEntryPointData(i, dataArrayStr)) {
                    TestLog.debug(TEST_NAME + " CRITICAL: Failed to parse EP_" + i + "_DATA");
                    return false;
                }
            }
            
            TestLog.debug(TEST_NAME + " Loaded " + expectedDefaults.numEntryPoints + " entry point configurations");
            configLoaded = true;
            return true;
            
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Required configuration key not found in droid.cfg");
            TestLog.debug(TEST_NAME + " CRITICAL: " + e.getMessage());
            TestLog.debug(TEST_NAME + " CRITICAL: All EP_*_DATA keys must be present in [" + CONFIG_SECTION + "] section");
            e.printStackTrace();
            return false;
        } catch (IOException e) {
            TestLog.debug(TEST_NAME + " CRITICAL: IOException reading config: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception reading config: " + e.getMessage());
            e.printStackTrace();
            return false;
        } finally {
            // Always close the config file to avoid resource leaks
            try {
                droidConfig.closeFile();
            } catch (Exception e) {
                TestLog.debug(TEST_NAME + " WARNING: Exception closing droid.cfg: " + e.getMessage());
            }
        }
    }
    
    /**
     * Parse entry point data array from config string
     * Format: "0x01151000,0x327200,2"
     * Maps to: {frequency, symbol_rate, FEC_inner}
     */
    private boolean parseEntryPointData(int index, String dataStr) {
        try {
            // Remove quotes and whitespace
            dataStr = dataStr.trim();
            if (dataStr.startsWith("\"")) {
                dataStr = dataStr.substring(1);
            }
            if (dataStr.endsWith("\"")) {
                dataStr = dataStr.substring(0, dataStr.length() - 1);
            }
            
            // Split by comma
            String[] parts = StringHelper.splitString(dataStr, ',');
            
            if (parts.length != 3) {
                TestLog.debug(TEST_NAME + " ERROR: EP_" + index + "_DATA must have 3 values (frequency, symbol_rate, FEC_inner), found " + parts.length);
                return false;
            }
            
            // Parse each field
            // Index 0: frequency (hex long)
            expectedDefaults.frequency[index] = StringHelper.parseHexLong(parts[0].trim());
            
            // Index 1: symbol_rate (hex long)
            expectedDefaults.symbolRate[index] = StringHelper.parseHexLong(parts[1].trim());
            
            // Index 2: FEC_inner (decimal int)
            expectedDefaults.fecInner[index] = Integer.parseInt(parts[2].trim());
            
            return true;
            
        } catch (NumberFormatException e) {
            TestLog.debug(TEST_NAME + " ERROR: Number format exception parsing EP_" + index + "_DATA: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " ERROR: Exception parsing EP_" + index + "_DATA: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
    
    /**
     * Helper method to read integer configuration value
     * Throws exception if key is not found - no defaults allowed
     */
    private int readConfigValue(DroidConfig config, String key) throws InvalidParameterException {
        try {
            int value = config.getInteger(CONFIG_SECTION, key);
            return value;
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " readConfigValue failed");
            throw e;
        }
    }

    public void execute() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " EXECUTE: ENTRY POINTS FACTORY RESET TEST");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Load post-reset delay from configuration
            DroidConfig droidConfig = null;
            boolean configOpened = false;
            try {
                droidConfig = new DroidConfig();
                int status = droidConfig.openDroidCfgFile();
                if (status == 0) {
                    configOpened = true;
                    try {
                        expectedDefaults.postResetDelay = droidConfig.getInteger(CONFIG_SECTION, "POST_RESET_DELAY_MS");
                    } catch (InvalidParameterException e) {
                        // Use default
                    }
                }
            } catch (Exception e) {
                // Use default
            } finally {
                if (configOpened && droidConfig != null) {
                    try {
                        droidConfig.closeFile();
                    } catch (Exception e) {
                        // Ignore close exceptions
                    }
                }
            }
            
            // Reset validation state
            validationComplete = false;
            validationResult = false;
            
            // Step 1: Perform factory reset
            TestLog.debug(TEST_NAME + " Step 1: Performing factory reset...");
            if (!performFactoryReset()) {
                TestLog.debug(TEST_NAME + " FAIL: Factory reset failed");
                setResult(FAIL);
                return;
            }
            TestLog.debug(TEST_NAME + " Factory reset completed, waiting " + expectedDefaults.postResetDelay + " ms before validation");
            
            // Step 2: Start timer for post-reset delay - validation will happen in waitTimeComplete()
            timerManager.setWaitTime(expectedDefaults.postResetDelay);
            
            // Stall to keep test alive until validation completes in timer callback
            int stallTimeout = expectedDefaults.postResetDelay + 5000;
            stall(stallTimeout);
            
            // Note: Execution continues here immediately after stall() call (non-blocking)
            // The actual validation and result setting happens in waitTimeComplete() callback
            // The test framework will wait for stall timeout or wakeup() before calling unInit()
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
    }
    
    /**
     * Step 1: Perform factory reset using PersistentStoreManager
     * Storage module (nvreset.c) will automatically set CLIENT_DEFAULT_SATELLITE_TUNING_DATA
     */
    private boolean performFactoryReset() {
        try {
            // Prepare reset array with NV_ALL_ITEM
            int[] nvramItems = { NvramItemType.NV_ALL_ITEM };
            
            persistentStoreManager.resetSettings(nvramItems);
            systemManager.setupDone(true);
            
            return true;
            
        } catch (PersistentStoreException e) {
            TestLog.debug(TEST_NAME + " ERROR: PersistentStoreException during factory reset: " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " ERROR: Exception during factory reset: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
    
    /**
     * Step 2: Validate entry points - compare NVRAM values with CLIENT_DEFAULT_SATELLITE_TUNING_DATA
     */
    private boolean validateEntryPoints() {
        TestLog.debug(TEST_NAME + " Step 2: Validating entry points...");
        
        boolean allValidationsPassed = true;
        int totalChecks = 0;
        int passedChecks = 0;
        
        try {
            // Get TransportStreamList first to determine actual number of entry points
            TransportStreamList tsList = transportStreamManager.getTransportStreamList();
            
            if (tsList == null) {
                TestLog.debug(TEST_NAME + " FAIL: Could not retrieve TransportStreamList");
                return false;
            }
            
            // Count entry points in TransportStreamList
            int numEntryPoints = 0;
            tsList.setCurrentIndex(0);
            while (tsList.hasMoreElements()) {
                numEntryPoints++;
                if (tsList.hasNext()) {
                    tsList.next();
                }
            }
            
            // Load configuration based on actual entry point count
            if (!loadConfiguration(numEntryPoints)) {
                TestLog.debug(TEST_NAME + " CRITICAL: Failed to load configuration from droid.cfg");
                return false;
            }
            
            // Validate default entry point index
            totalChecks++;
            
            int actualEntryPoint = transportStreamManager.getDefaultTransportStreamIndex(
                FrontEndType.SATELLITE, 
                TransportStreamManager.ENTRY_POINT_LIST_SRC_NVRAM
            );
            
            if (actualEntryPoint == expectedDefaults.defaultEntryPointIndex) {
                passedChecks++;
            } else {
                TestLog.debug(TEST_NAME + " FAIL: Default entry point index mismatch");
                TestLog.debug(TEST_NAME + "   Expected: " + expectedDefaults.defaultEntryPointIndex);
                TestLog.debug(TEST_NAME + "   Actual: " + actualEntryPoint);
                allValidationsPassed = false;
            }
            
            // Iterate through entry points using next() to retrieve and advance
            // After setCurrentIndex(0), the iterator is positioned at the start
            // Call next() to retrieve each element and advance the iterator
            tsList.setCurrentIndex(0);
            
            for (int epIndex = 0; epIndex < expectedDefaults.numEntryPoints; epIndex++) {
                totalChecks++;
                
                try {
                    // Get TransportStream object using next() - retrieves element and advances
                    TransportStream ts = (TransportStream) tsList.next();
                    
                    if (ts == null) {
                        TestLog.debug(TEST_NAME + " FAIL: TransportStream object is null at EP" + epIndex);
                        allValidationsPassed = false;
                        break;
                    }
                    
                    // Get DVBDeliveryDescriptor from TransportStream
                    DVBDeliveryDescriptor dd = ts.getDeliveryDescriptor();
                    
                    if (dd == null) {
                        TestLog.debug(TEST_NAME + " FAIL: DVBDeliveryDescriptor is null at EP" + epIndex);
                        allValidationsPassed = false;
                        break;
                    }
                    
                    // Validate frequency
                    boolean frequencyMatch = (dd.getFrequency() == expectedDefaults.frequency[epIndex]);
                    
                    // Validate symbol rate
                    boolean symbolRateMatch = (dd.getSymbolRate() == expectedDefaults.symbolRate[epIndex]);
                    
                    // Validate FEC Inner Rate
                    boolean fecMatch = (dd.getFECInnerRate() == expectedDefaults.fecInner[epIndex]);
                    
                    // Check if all fields match for this entry point
                    if (frequencyMatch && symbolRateMatch && fecMatch) {
                        passedChecks++;
                    } else {
                        TestLog.debug(TEST_NAME + " FAIL: EP" + epIndex + " validation failed");
                        TestLog.debug(TEST_NAME + "   Frequency - Expected: 0x" + StringHelper.longToHexString(expectedDefaults.frequency[epIndex]).toUpperCase() + ", Got: 0x" + StringHelper.longToHexString(dd.getFrequency()).toUpperCase());
                        TestLog.debug(TEST_NAME + "   Symbol Rate - Expected: 0x" + StringHelper.longToHexString(expectedDefaults.symbolRate[epIndex]).toUpperCase() + ", Got: 0x" + StringHelper.longToHexString(dd.getSymbolRate()).toUpperCase());
                        TestLog.debug(TEST_NAME + "   FEC Inner - Expected: " + expectedDefaults.fecInner[epIndex] + ", Got: " + dd.getFECInnerRate());
                        allValidationsPassed = false;
                        break;
                    }
                    
                } catch (Exception e) {
                    TestLog.debug(TEST_NAME + " ERROR: Exception at EP" + epIndex + ": " + e.getMessage());
                    e.printStackTrace();
                    allValidationsPassed = false;
                    break;
                }
            }
            
            // Log final validation summary
            TestLog.debug(TEST_NAME + " ========================================");
            TestLog.debug(TEST_NAME + " Validation Result: " + totalChecks + " checks, " + passedChecks + " passed, " + (totalChecks - passedChecks) + " failed");
            TestLog.debug(TEST_NAME + " Overall: " + (allValidationsPassed ? "PASS" : "FAIL"));
            TestLog.debug(TEST_NAME + " ========================================");
            
            return allValidationsPassed;
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " ERROR: Exception during validation: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
    
    /**
     * TimerListener callback - invoked when post-reset timer expires
     * Performs validation and sets test result, then wakes up to complete test
     */
    public void waitTimeComplete() {
        try {
            // Perform validation
            validationResult = validateEntryPoints();
            validationComplete = true;
            
            // Set test result based on validation outcome
            if (validationResult) {
                TestLog.debug(TEST_NAME + " TEST PASSED");
                setResult(PASS);
            } else {
                TestLog.debug(TEST_NAME + " TEST FAILED");
                setResult(FAIL);
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception in waitTimeComplete: " + e.getMessage());
            e.printStackTrace();
            validationResult = false;
            validationComplete = true;
            setResult(FAIL);
        }
    }
    
    /**
     * Cleanup - release resources
     */
    public void unInit() {
        // Deregister timer listener
        if (timerManager != null) {
            timerManager.deRegisterTimerListener(this);
        }
        
        systemManager = null;
        persistentStoreManager = null;
        transportStreamManager = null;
        timerManager = null;
        expectedDefaults = null;
    }
}

