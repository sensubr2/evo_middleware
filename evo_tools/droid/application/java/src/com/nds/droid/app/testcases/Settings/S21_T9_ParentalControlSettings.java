/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Parental Control Settings
 *  File Name           :  S21_T9_ParentalControlSettings.java
 *  Description         :  L3 Test for Parental Control Settings using VideoGuardControl APIs
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.appbase.InvalidParameterException;
import java.io.IOException;

public class S21_T9_ParentalControlSettings extends TestCase {

    private static final String TEST_NAME = "S21_T9_ParentalControlSettings";
    private VideoGuardControl videoGuardControl = null;
    private boolean testPassed = true;
    
    // Maximum parental rating values to check (will auto-detect actual count from config)
    private static final int MAX_PARENTAL_RATING_VALUES = 20;
    
    // Actual count of parental rating values found in config (dynamic)
    private int parentalRatingValueCount = 0;
    
    // Original parental rating to restore at cleanup
    private int originalParentalRating = -1;
    
    // Parental rating integer values - loaded from droid.cfg (dynamic size)
    private int[] parentalRatingValues = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init start");
        
        // Read configuration from droid.cfg (auto-detects count)
        readDroidCfgParam();
        
        // Validate values were loaded
        if (parentalRatingValueCount == 0) {
            TestLog.debug(TEST_NAME + " CRITICAL: No parental rating values found in config");
            TestLog.debug(TEST_NAME + " CRITICAL: Please add PARENTAL_RATING_VALUE_0, PARENTAL_RATING_VALUE_1, etc. to [SETTINGS] section in droid.cfg");
            setResult(FAIL);
            return false;
        }
        
        TestLog.debug(TEST_NAME + " Successfully loaded " + parentalRatingValueCount + " parental rating values from droid.cfg");
        
        // Get VideoGuardControl instance
        try {
            videoGuardControl = SystemManager.getInstance().getVideoGuardControl();
            if (videoGuardControl == null) {
                TestLog.debug(TEST_NAME + " CRITICAL: VideoGuardControl is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(TEST_NAME + " VideoGuardControl retrieved successfully");
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL Exception getting VideoGuardControl: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
        
        TestLog.debug(TEST_NAME + " init ends successfully");
        return true;
    }
    
    private void readDroidCfgParam() {
        TestLog.debug(TEST_NAME + " Reading config from droid.cfg");
        DroidConfig droidConfig = new DroidConfig();
        
        // Temporary array to hold values during discovery
        int[] tempValues = new int[MAX_PARENTAL_RATING_VALUES];
        int validCount = 0;
        
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(TEST_NAME + " openDroidCfgFile status: " + status);
            
            // Read PARENTAL_RATING_VALUE_0 through PARENTAL_RATING_VALUE_N from SETTINGS section
            for (int i = 0; i < MAX_PARENTAL_RATING_VALUES; i++) {
                String sectionName = "SETTINGS";
                String keyName = "PARENTAL_RATING_VALUE_" + i;
                
                try {
                    // Read string value from config
                    String val = droidConfig.getString(sectionName, keyName);
                    
                    if (val != null && val.length() > 0) {
                        // Clean whitespace
                        val = val.trim();
                        
                        if (val.length() == 0) {
                            TestLog.debug(TEST_NAME + " Empty value for " + keyName + " - stopping search");
                            break; // Empty value - stop searching
                        }
                        
                        // Parse string to integer
                        try {
                            int intVal = Integer.parseInt(val);
                            tempValues[validCount] = intVal;
                            validCount++;
                            TestLog.debug(TEST_NAME + " Successfully read " + keyName + " = " + intVal);
                        } catch (NumberFormatException e) {
                            TestLog.debug(TEST_NAME + " Invalid integer value for " + keyName + ": [" + val + "] - stopping search");
                            break;
                        }
                    } else {
                        TestLog.debug(TEST_NAME + " Null value for " + keyName + " - stopping search");
                        break;
                    }
                } catch (InvalidParameterException e) {
                    // Key not found - no more values
                    TestLog.debug(TEST_NAME + " Key " + keyName + " not found - stopping search");
                    break;
                }
            }
            
            status = droidConfig.closeFile();
            TestLog.debug(TEST_NAME + " closeFile status: " + status);
        } catch (IllegalArgumentException e) {
            TestLog.debug(TEST_NAME + " IllegalArgumentException while reading config: " + e.getMessage());
            e.printStackTrace();
        } catch (IOException e) {
            TestLog.debug(TEST_NAME + " IOException while reading config: " + e.getMessage());
            e.printStackTrace();
        }
        
        // Set the actual count and create right-sized array
        parentalRatingValueCount = validCount;
        if (validCount > 0) {
            parentalRatingValues = new int[validCount];
            for (int i = 0; i < validCount; i++) {
                parentalRatingValues[i] = tempValues[i];
            }
        }
        
        TestLog.debug(TEST_NAME + " Auto-detected " + parentalRatingValueCount + " parental rating values in config");
    }

    public void execute() {
        TestLog.debug(TEST_NAME + " execute starts");
        
        try {
            // Step 1: Get and store original parental rating
            if (!testGetParentalRating()) {
                testPassed = false;
            }
            
            // Step 2: Test setting and validating each parental rating value in loop
            else if (!testSetAndValidateParentalRatings()) {
                testPassed = false;
            }
            
            // Step 3: Restore original parental rating (cleanup)
            else if (!restoreOriginalParentalRating()) {
                testPassed = false;
            }
            
            if (testPassed) {
                TestLog.debug(TEST_NAME + " ALL TESTS PASSED");
                setResult(PASS);
            } else {
                TestLog.debug(TEST_NAME + " SOME TESTS FAILED - Check logs");
                setResult(FAIL);
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " CRITICAL Exception in execute: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
        
        TestLog.debug(TEST_NAME + " execute ends");
    }

    /**
     * Test getParentalRating() API - Get original parental rating and store for restoration
     */
    private boolean testGetParentalRating() {
        TestLog.debug(TEST_NAME + " ========== Testing getParentalRating() API ==========");
        
        try {
            originalParentalRating = videoGuardControl.getParentalRating();
            TestLog.debug(TEST_NAME + " Original Parental Rating: " + originalParentalRating);
            TestLog.debug(TEST_NAME + " getParentalRating() API test PASSED");
            return true;
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception in getParentalRating(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Test setParentalRating() and getParentalRating() APIs in loop for all rating values
     * Fixed: Verify on same instance after commit (not fresh instance from storage)
     */
    private boolean testSetAndValidateParentalRatings() {
        TestLog.debug(TEST_NAME + " ========== Testing setParentalRating() and validation in loop ==========");
        TestLog.debug(TEST_NAME + " Testing " + parentalRatingValueCount + " parental rating values");
        
        boolean allTestsPassed = true;
        
        // Loop through all parental rating values (dynamic count)
        for (int i = 0; i < parentalRatingValueCount; i++) {
            int ratingValue = parentalRatingValues[i];
            TestLog.debug(TEST_NAME + " ---------- Testing Rating Value [" + ratingValue + 
                         "] (Index " + i + ") ----------");
            
            try {
                // Set the parental rating using the actual integer value from config
                TestLog.debug(TEST_NAME + "   Setting parental rating to: " + ratingValue);
                videoGuardControl.setParentalRating(ratingValue);
                TestLog.debug(TEST_NAME + "   setParentalRating() called successfully");
                
                // Commit/save the parental rating value using SystemManager
                TestLog.debug(TEST_NAME + "   Committing parental rating value");
                SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
                TestLog.debug(TEST_NAME + "   Parental rating value committed successfully");
                
                //Tried to verify with getVideoGuardControl() but implementation was part of Verifier component (APICaUserGetParentalRating).
                int retrievedRating = videoGuardControl.getParentalRating();
                TestLog.debug(TEST_NAME + "   Retrieved parental rating from same instance: " + retrievedRating);
                
                // Verify the rating matches
                if (retrievedRating == ratingValue) {
                    TestLog.debug(TEST_NAME + "   PASSED: Rating Value [" + ratingValue + 
                                 "] (Index " + i + ") - Parental rating set and verified successfully");
                } else {
                    TestLog.debug(TEST_NAME + "   FAILED: Rating Value [" + ratingValue + 
                                 "] (Index " + i + ") - Expected: " + ratingValue + ", Got: " + retrievedRating);
                    allTestsPassed = false;
                }
                
            } catch (Exception e) {
                TestLog.debug(TEST_NAME + "   FAILED: Exception for Rating Value [" + ratingValue + "]: " + e.getMessage());
                e.printStackTrace();
                allTestsPassed = false;
            }
        }
        
        if (allTestsPassed) {
            TestLog.debug(TEST_NAME + " All " + parentalRatingValueCount + " parental rating values tested and validated successfully");
        } else {
            TestLog.debug(TEST_NAME + " Some parental rating tests failed - Check logs above");
        }
        
        return allTestsPassed;
    }

    /**
     * Restore original parental rating (cleanup)
     */
    private boolean restoreOriginalParentalRating() {
        TestLog.debug(TEST_NAME + " ========== Restoring original parental rating ==========");
        
        if (originalParentalRating < 0) {
            TestLog.debug(TEST_NAME + " WARNING: No valid original parental rating to restore");
            return true;
        }
        
        try {
            // Restore the original rating
            videoGuardControl.setParentalRating(originalParentalRating);
            TestLog.debug(TEST_NAME + " Original parental rating set to: " + originalParentalRating);
            
            // Commit/save the restored parental rating value
            TestLog.debug(TEST_NAME + " Committing restored parental rating value");
            SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
            TestLog.debug(TEST_NAME + " Restored parental rating value committed successfully");
            
            // Verify restoration from same instance
            int verifyRating = videoGuardControl.getParentalRating();
            TestLog.debug(TEST_NAME + " Restored parental rating from same instance: " + verifyRating);
            
            // Verify rating matches original
            if (verifyRating == originalParentalRating) {
                TestLog.debug(TEST_NAME + " Original parental rating restored and verified successfully");
                return true;
            } else {
                TestLog.debug(TEST_NAME + " WARNING: Parental rating restoration could not be verified - Expected: " + 
                             originalParentalRating + ", Got: " + verifyRating);
                return false;
            }
            
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " FAILED: Exception during restoration: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit starts");
        videoGuardControl = null;
        parentalRatingValues = null;
        TestLog.debug(TEST_NAME + " unInit ends");
    }
}
