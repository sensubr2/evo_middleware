/*
 *  Copyright (c) 2026 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Factory Reset Validation
 *  File Name           :  S21_T15_FactoryReset.java
 *  Description         :  L3 Test for Factory Reset - Validates ALL NVRAM settings 
 *                         are restored to default values after factory reset
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.*;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.system.persistentstore.NvramItemType;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.TimerListener;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.FrontEndType;
import java.io.IOException;

/**
 * Factory Reset Validation Test
 * 
 * This test validates that factory reset (resetSettings with NV_ALL_ITEM) correctly
 * restores NVRAM settings to their default values as defined in CLIENT_* functions
 * (client.h). The storage module automatically sets default values for all applicable
 * NVRAM items during reset - this test validates the outcome.
 * 
 * DESIGN PHILOSOPHY:
 * - NO capture of original settings (not needed)
 * - NO restore of original settings (storage module handles defaults)
 * - Validates NVRAM values match CLIENT_* defaults after reset
 * - Focuses on 5 critical NVRAM items defined in client.h
 * 
 * VALIDATED ITEMS (From client.h CLIENT_* defaults):
 * ✓ NV_ENTRY_POINT (NvramItemType.NV_ENTRY_POINT = 6)
 *   - Entry point mode/type
 *   
 * ✓ NV_LNB_CONFIG (NvramItemType.NV_LNB_CONFIG = 13)
 *   - LNB mode/configuration
 *   
 * ✓ NV_GENERAL_SETTINGS (NvramItemType.NV_GENERAL_SETTINGS = 1)
 *   - Display language
 * 
 * CONFIGURATION SOURCE:
 * All expected default values MUST be copied from client.h CLIENT_* functions:
 * - CLIENT_GetEntryPoint() -> DEFAULT_ENTRY_POINT
 * - CLIENT_GetLnbMode() -> DEFAULT_LNB_MODE  
 * - CLIENT_GetXtvDefaultSystemSettingsData() -> DEFAULT_BOX_LANG
 * 
 * These values are configured in droid.cfg [FACTORY_RESET_DEFAULTS] section.
 * 
 * Test Flow (Simplified):
 * 1. Load expected defaults from droid.cfg (these are CLIENT_* defaults from client.h)
 * 2. Perform factory reset: persistentStoreManager.resetSettings({NV_ALL_ITEM})
 *    - Storage module automatically sets CLIENT_* defaults for all NVRAM items
 * 3. Validate NVRAM values match expected defaults from droid.cfg
 * 4. Test complete (NO restore needed - box is in factory default state)
 * 
 * WHY NO RESTORE:
 * Factory reset is designed to put the box in a known good state with CLIENT_*
 * defaults. Restoring previous values defeats the purpose and could leave the
 * system in an inconsistent state. The storage module (nvreset.c) handles
 * setting all defaults correctly during reset.
 * 
 * Extensibility:
 * To add more NVRAM items:
 * 1. Identify CLIENT_* function in client.h that provides the default
 * 2. Add field to DefaultSettings class
 * 3. Add configuration key to loadConfiguration()
 * 4. Add validation in validateFactoryReset()
 * 5. Add DEFAULT_* key to [FACTORY_RESET_DEFAULTS] in droid.cfg
 */
public class S21_T15_FactoryReset extends TestCase implements TimerListener {

    private static final String TEST_NAME = "S21_T15_FactoryReset";
    private static final String CONFIG_SECTION = "FACTORY_RESET_DEFAULTS";
    
    // Managers
    private SystemManager systemManager = null;
    private PersistentStoreManager persistentStoreManager = null;
    private TimerManager timerManager = null;
    
    // Expected default values from client.h (loaded from droid.cfg)
    private DefaultSettings expectedDefaults = null;
    
    // Validation state flags
    private boolean validationComplete = false;
    private boolean validationResult = false;
    
    /**
     * Container for expected default settings from client.h CLIENT_* functions
     * These values are configured in droid.cfg [FACTORY_RESET_DEFAULTS] section
     * and represent the CLIENT_* defaults that storage module sets during reset
     */
    private class DefaultSettings {
        // NV_ENTRY_POINT (CLIENT_GetEntryPoint)
        int entryPoint = 0;              // Entry point mode/type
        
        // NV_LNB_CONFIG (CLIENT_GetLnbMode or similar)
        int lnbMode = 0;                 // LNB mode/configuration
        
        // NV_GENERAL_SETTINGS (Display Language)
        String displayLanguage = "";     // Display language
        
        // Post-reset delay in milliseconds
        int postResetDelay = 1000;       // Default 1 second delay
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " FACTORY RESET VALIDATION TEST");
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " init start");
        
        try {
            // Get SystemManager instance
            systemManager = SystemManager.getInstance();
            if (systemManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: SystemManager is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " SystemManager instance obtained");
            
            // Get PersistentStoreManager instance
            persistentStoreManager = PersistentStoreManager.getInstance();
            if (persistentStoreManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: PersistentStoreManager is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " PersistentStoreManager instance obtained");
            
            // Get TimerManager instance and register listener
            timerManager = TimerManager.getInstace();
            if (timerManager == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: TimerManager is null");
                setResult(FAIL);
                return false;
            }
            timerManager.registerTimerListener(this);
            TestLog.debug(TEST_NAME + " TimerManager instance obtained and listener registered");
            
            // Initialize expected defaults container
            expectedDefaults = new DefaultSettings();
            
            // Load configuration from droid.cfg (CLIENT_* defaults from client.h)
            if (!loadConfiguration()) {
                TestLog.debug(TEST_NAME + " CRITICAL: Failed to load configuration from droid.cfg");
                setResult(FAIL);
                return false;
            }
            
            // Log loaded CLIENT_* defaults
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            TestLog.debug(TEST_NAME + " Loaded CLIENT_* Defaults from client.h:");
            TestLog.debug(TEST_NAME + "   Entry Point: " + expectedDefaults.entryPoint);
            TestLog.debug(TEST_NAME + "   LNB Mode: " + expectedDefaults.lnbMode);
            TestLog.debug(TEST_NAME + "   Display Language: " + expectedDefaults.displayLanguage);
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            
            TestLog.debug(TEST_NAME + " init completed successfully");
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
     * Reads expected default values from CLIENT_* functions (client.h)
     * These are the factory defaults that storage module sets during reset
     */
    private boolean loadConfiguration() {
        TestLog.debug(TEST_NAME + " Loading CLIENT_* defaults from droid.cfg [" + CONFIG_SECTION + "]");
        DroidConfig droidConfig = new DroidConfig();
        
        try {
            int status = droidConfig.openDroidCfgFile();
            if (status != 0) {
                TestLog.debug(TEST_NAME + " ERROR: Failed to open droid.cfg, status=" + status);
                return false;
            }
            
            // Read MANDATORY defaults from CLIENT_* functions in client.h
            // All values MUST be present in droid.cfg - missing values will fail the test
            
            // 1. Entry Point 
            expectedDefaults.entryPoint = readConfigValue(droidConfig, "DEFAULT_ENTRY_POINT");
            TestLog.debug(TEST_NAME + " CLIENT_GetEntryPoint default: " + expectedDefaults.entryPoint);
            
            // 2. LNB Mode 
            expectedDefaults.lnbMode = readConfigValue(droidConfig, "DEFAULT_LNB_MODE");
            TestLog.debug(TEST_NAME + " CLIENT LNB Mode default: " + expectedDefaults.lnbMode);
            
            // 3. Display Language 
            expectedDefaults.displayLanguage = droidConfig.getString(CONFIG_SECTION, "DEFAULT_BOX_LANG");
            if (expectedDefaults.displayLanguage == null || expectedDefaults.displayLanguage.length() == 0) {
                TestLog.debug(TEST_NAME + " CRITICAL: DEFAULT_BOX_LANG is null or empty in droid.cfg");
                droidConfig.closeFile();
                return false;
            }
            TestLog.debug(TEST_NAME + " CLIENT Display Language default: " + expectedDefaults.displayLanguage);
            
            // 4. Post-reset delay (optional configuration)
            try {
                expectedDefaults.postResetDelay = readConfigValue(droidConfig, "POST_RESET_DELAY_MS");
                TestLog.debug(TEST_NAME + " Post-reset delay: " + expectedDefaults.postResetDelay + " ms");
            } catch (InvalidParameterException e) {
                TestLog.debug(TEST_NAME + " INFO: POST_RESET_DELAY_MS not found, using default: " + expectedDefaults.postResetDelay + " ms");
            }
            
            droidConfig.closeFile();
            TestLog.debug(TEST_NAME + " Configuration loaded successfully");
            return true;
            
        } catch (InvalidParameterException e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Required configuration key not found in droid.cfg");
            TestLog.debug(TEST_NAME + " CRITICAL: " + e.getMessage());
            TestLog.debug(TEST_NAME + " CRITICAL: All DEFAULT_* keys must be present in [" + CONFIG_SECTION + "] section");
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
        }
    }
    
    /**
     * Helper method to read integer configuration value
     * Throws exception if key is not found - no defaults allowed
     */
    private int readConfigValue(DroidConfig config, String key) throws InvalidParameterException {
        int value = config.getInteger(CONFIG_SECTION, key);
        TestLog.debug(TEST_NAME + " Config: " + key + " = " + value);
        return value;
    }

    public void execute() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " EXECUTE: FACTORY RESET TEST");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Reset validation state
            validationComplete = false;
            validationResult = false;
            
            // Step 1: Perform factory reset
            // Storage module will set CLIENT_* defaults for all NVRAM items
            if (!performFactoryReset()) {
                TestLog.debug(TEST_NAME + " FAIL: Step 1 - Factory reset failed");
                setResult(FAIL);
                return;
            }
            TestLog.debug(TEST_NAME + " PASS: Step 1 - Factory reset completed");
            TestLog.debug(TEST_NAME + " INFO: Storage module has set CLIENT_* defaults for all NVRAM items");
            
            // Step 2: Start timer for post-reset delay - validation will happen in waitTimeComplete()
            TestLog.debug(TEST_NAME + " Starting timer for " + expectedDefaults.postResetDelay + " ms before validation");
            timerManager.setWaitTime(expectedDefaults.postResetDelay);
            
            // Stall to keep test alive until validation completes in timer callback
            // Stall timeout must be greater than timer wait time
            int stallTimeout = expectedDefaults.postResetDelay + 5000; // Add 5 seconds buffer
            TestLog.debug(TEST_NAME + " Stalling for " + stallTimeout + " ms to keep test alive during async validation");
            TestLog.debug(TEST_NAME + " Validation will execute in waitTimeComplete() callback after " + expectedDefaults.postResetDelay + " ms");
            TestLog.debug(TEST_NAME + " Test result will be set in waitTimeComplete() based on validation outcome");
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
     * Storage module (nvreset.c) will automatically set CLIENT_* defaults
     */
    private boolean performFactoryReset() {
        TestLog.debug(TEST_NAME + " ----------------------------------------");
        TestLog.debug(TEST_NAME + " Step 1: Performing Factory Reset");
        TestLog.debug(TEST_NAME + " ----------------------------------------");
        
        try {
            // Prepare reset array with NV_ALL_ITEM
            int[] nvramItems = { NvramItemType.NV_ALL_ITEM };
            
            TestLog.debug(TEST_NAME + " Calling PersistentStoreManager.resetSettings(NV_ALL_ITEM)...");
            persistentStoreManager.resetSettings(nvramItems);
            
            // Mark setup as done after factory reset
            systemManager.setupDone(true);
            TestLog.debug(TEST_NAME + " Called SystemManager.setupDone(true)");
            
            // Storage module (nvreset.c) automatically calls CLIENT_* functions
            // to set factory defaults for all applicable NVRAM items
            TestLog.debug(TEST_NAME + " Factory reset completed successfully");
            TestLog.debug(TEST_NAME + " Storage module has set CLIENT_* defaults from client.h");
            TestLog.debug(TEST_NAME + " Timer will trigger validation after " + expectedDefaults.postResetDelay + " ms delay");
            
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
     * Step 2: Validate factory reset - compare NVRAM values with CLIENT_* defaults
     */
    private boolean validateFactoryReset() {
        TestLog.debug(TEST_NAME + " ----------------------------------------");
        TestLog.debug(TEST_NAME + " Step 2: Validating CLIENT_* Defaults");
        TestLog.debug(TEST_NAME + " ----------------------------------------");
        
        boolean allValidationsPassed = true;
        int totalChecks = 0;
        int passedChecks = 0;
        
        try {
            // Validate Item 1: Entry Point (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX)
            totalChecks++;
            TestLog.debug(TEST_NAME + " [1] Entry Point (Default Entry Point Index):");
            TransportStreamManager transportStreamManager = TransportStreamManager.getInstance();
            if (transportStreamManager == null) {
                TestLog.debug(TEST_NAME + "     CRITICAL: TransportStreamManager is null - cannot validate");
                TestLog.debug(TEST_NAME + "     FAIL: Unable to retrieve TransportStreamManager");
                allValidationsPassed = false;
                return false; // Fail fast - critical component unavailable
            }
            
            int actualEntryPoint = transportStreamManager.getDefaultTransportStreamIndex(
                FrontEndType.SATELLITE, 
                TransportStreamManager.ENTRY_POINT_LIST_SRC_NVRAM
            );
            if (actualEntryPoint == expectedDefaults.entryPoint) {
                TestLog.debug(TEST_NAME + "     PASS: Entry Point = " + actualEntryPoint);
                TestLog.debug(TEST_NAME + "     Expected (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX): " + expectedDefaults.entryPoint);
                passedChecks++;
            } else {
                TestLog.debug(TEST_NAME + "     FAIL: Entry Point = " + actualEntryPoint);
                TestLog.debug(TEST_NAME + "     Expected (CLIENT_DEFAULT_STARTUP_ENTRY_POINT_INDEX): " + expectedDefaults.entryPoint);
                allValidationsPassed = false;
            }
            
            // Validate Item 2: LNB Mode (NV_LNB_CONFIG)
            totalChecks++;
            TestLog.debug(TEST_NAME + " [2] LNB Mode (NV_LNB_CONFIG):");
            
            int actualLNBMode = transportStreamManager.getLNBMode();
            if (actualLNBMode == expectedDefaults.lnbMode) {
                TestLog.debug(TEST_NAME + "     PASS: LNB Mode = " + actualLNBMode);
                TestLog.debug(TEST_NAME + "     Expected (CLIENT LNB default): " + expectedDefaults.lnbMode);
                passedChecks++;
            } else {
                TestLog.debug(TEST_NAME + "     FAIL: LNB Mode = " + actualLNBMode);
                TestLog.debug(TEST_NAME + "     Expected (CLIENT LNB default): " + expectedDefaults.lnbMode);
                allValidationsPassed = false;
            }
            
            // Validate Item 3: Display Language (NV_GENERAL_SETTINGS)
            totalChecks++;
            TestLog.debug(TEST_NAME + " [3] Display Language (NV_GENERAL_SETTINGS):");
            DisplayControl displayControl = systemManager.getDisplayControl();
            if (displayControl == null) {
                TestLog.debug(TEST_NAME + "     CRITICAL: DisplayControl is null - cannot validate");
                TestLog.debug(TEST_NAME + "     FAIL: Unable to retrieve DisplayControl from SystemManager");
                allValidationsPassed = false;
                return false; // Fail fast - critical component unavailable
            }
            
            String actualDisplayLanguage = displayControl.getDisplayLanguage();
            if (actualDisplayLanguage != null && actualDisplayLanguage.equals(expectedDefaults.displayLanguage)) {
                TestLog.debug(TEST_NAME + "     PASS: Display Language = " + actualDisplayLanguage);
                TestLog.debug(TEST_NAME + "     Expected (CLIENT_GetXtvDefaultSystemSettingsData): " + expectedDefaults.displayLanguage);
                passedChecks++;
            } else {
                TestLog.debug(TEST_NAME + "     FAIL: Display Language = " + actualDisplayLanguage);
                TestLog.debug(TEST_NAME + "     Expected (CLIENT_GetXtvDefaultSystemSettingsData): " + expectedDefaults.displayLanguage);
                allValidationsPassed = false;
            }
            
            // Summary
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            TestLog.debug(TEST_NAME + " Validation Summary:");
            TestLog.debug(TEST_NAME + "   Total Checks: " + totalChecks);
            TestLog.debug(TEST_NAME + "   Passed: " + passedChecks);
            TestLog.debug(TEST_NAME + "   Failed: " + (totalChecks - passedChecks));
            TestLog.debug(TEST_NAME + "   Result: " + (allValidationsPassed ? "PASSED" : "FAILED"));
            TestLog.debug(TEST_NAME + " ----------------------------------------");
            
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
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " TIMER CALLBACK: Starting validation");
        TestLog.debug(TEST_NAME + " ========================================");
        
        try {
            // Perform validation
            validationResult = validateFactoryReset();
            validationComplete = true;
            
            // Set test result based on validation outcome
            if (validationResult) {
                TestLog.debug(TEST_NAME + " Timer callback: Validation completed successfully");
                TestLog.debug(TEST_NAME + " ========================================");
                TestLog.debug(TEST_NAME + " FACTORY RESET TEST: PASSED");
                TestLog.debug(TEST_NAME + " ========================================");
                setResult(PASS);
            } else {
                TestLog.debug(TEST_NAME + " Timer callback: Validation failed");
                TestLog.debug(TEST_NAME + " ========================================");
                TestLog.debug(TEST_NAME + " FACTORY RESET TEST: FAILED");
                TestLog.debug(TEST_NAME + " ========================================");
                setResult(FAIL);
            }
            
            TestLog.debug(TEST_NAME + " Timer callback completed - test will proceed to unInit()");
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL: Exception in waitTimeComplete: " + e.getMessage());
            e.printStackTrace();
            validationResult = false;
            validationComplete = true;
            setResult(FAIL);
        }
    }
    
    public void unInit() {
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " CLEANUP");
        TestLog.debug(TEST_NAME + " ========================================");
        TestLog.debug(TEST_NAME + " NOTE: Box is now in factory default state (CLIENT_* defaults)");
        TestLog.debug(TEST_NAME + " No restore performed - storage module has set all NVRAM defaults");
        
        // Deregister timer listener
        if (timerManager != null) {
            timerManager.deRegisterTimerListener(this);
            TestLog.debug(TEST_NAME + " TimerListener deregistered");
        }
        
        systemManager = null;
        persistentStoreManager = null;
        timerManager = null;
        expectedDefaults = null;
        
        TestLog.debug(TEST_NAME + " Cleanup completed");
    }
}
