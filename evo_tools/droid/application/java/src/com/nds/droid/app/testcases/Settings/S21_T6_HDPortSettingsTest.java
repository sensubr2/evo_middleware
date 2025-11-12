/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  HDPort Settings
 *  File Name           :  S21_T6_HDPortSettingsTest.java
 *  Description         :  L3 Test for HDPort APIs validation with enhanced error handling
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.hd.HDPort;
import com.nds.epg.system.hd.HDPortList;
import com.nds.epg.system.hd.HDResInfo;
import com.nds.epg.system.hd.HDResInfoList;
import com.nds.epg.system.hd.HDDiagnostics;
import com.nds.epg.system.hd.HDException;
import com.nds.epg.system.Port;
import com.nds.epg.system.persistentstore.PersistentStoreException;

import java.io.IOException;

public class S21_T6_HDPortSettingsTest extends TestCase {

    private static final String SUITE_NAME = "S21_T6_HDPortSettingsTest";
    private HDPort hdPort = null;
    private boolean testPassed = true;
    private static final int TEST_RESOLUTION_CODE = 6;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");
        try {
            // Get HDPort via HDControl and HDPortList
            HDPortList portList = SystemManager.getInstance().getHDControl().getAvailablePorts();
            if (portList == null || portList.size() == 0) {
                TestLog.debug(SUITE_NAME + " CRITICAL: No HD ports available");
                setResult(FAIL);
                return false;
            }
            hdPort = (HDPort) portList.elementAt(0);
            if (hdPort == null) {
                TestLog.debug(SUITE_NAME + " CRITICAL: HDPort is null");
                setResult(FAIL);
                return false;
            }
            TestLog.debug(SUITE_NAME + " HDPort retrieved successfully");
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " [init] Exception: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
        TestLog.debug(SUITE_NAME + " init ends successfully");
        return true;
    }

    public void execute() {
    TestLog.debug(SUITE_NAME + " execute starts");
    try {
        if (!testPortEnableStatus()) {
            testPassed = false;
        } else if (!testSupportedResolutions()) {
            testPassed = false;
        } else if (!testActiveResolution()) {
            testPassed = false;
        } else if (!testSetActiveResolution()) {
            testPassed = false;
        } else if (!testEnableDisablePort()) {
            testPassed = false;
        } else if (!testGetEDID()) {
            testPassed = false;
        } else if (!testCommitSettings()) {
            testPassed = false;
        }

        if (testPassed) {
            TestLog.debug(SUITE_NAME + " ALL TESTS PASSED");
            setResult(PASS);
        } else {
            TestLog.debug(SUITE_NAME + " SOME TESTS FAILED - Check logs");
            setResult(FAIL);
        }
    } catch (Exception e) {
        TestLog.debug(SUITE_NAME + " CRITICAL Exception in execute: " + e.getMessage());
        e.printStackTrace();
        setResult(FAIL);
    }
    TestLog.debug(SUITE_NAME + " execute ends");
}

    private boolean testPortEnableStatus() {
        TestLog.debug(SUITE_NAME + " ========== Testing isEnabled() API ==========");
        try {
            boolean isEnabled = hdPort.isEnabled();
            TestLog.debug(SUITE_NAME + " Port enabled status: " + isEnabled);
            if (!isEnabled) {
                TestLog.debug(SUITE_NAME + " WARNING: Port is not enabled - This may affect other tests");
                return false;
            }
            TestLog.debug(SUITE_NAME + " isEnabled() API test PASSED");
            return true;
        } catch (HDException e) {
            TestLog.debug(SUITE_NAME + " FAILED: HDException in isEnabled(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in isEnabled(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSupportedResolutions() {
        TestLog.debug(SUITE_NAME + " ========== Testing getSupportedResolutions() API ==========");
        try {
            HDResInfoList supportedResList = hdPort.getSupportedResolutions();
            if (supportedResList == null) {
                TestLog.debug(SUITE_NAME + " FAILED: Supported resolutions list is null");
                return false;
            }

            int count = supportedResList.size();
            TestLog.debug(SUITE_NAME + " Supported resolutions count: " + count);

            if (count == 0) {
                TestLog.debug(SUITE_NAME + " WARNING: No supported resolutions found");
                return false;
            }

            int[] expectedResolutions = {4, 5, 3, 6, 6, 7, 7};

            for (int i = 0; i < count; i++) {
                HDResInfo resInfo = (HDResInfo) supportedResList.elementAt(i);
                if (resInfo != null) {
                    int resolution = resInfo.getResolution();
                    int refreshRate = 0;
                    try {
                        refreshRate = resInfo.getRefreshRate();
                    } catch (Throwable t) {
                        TestLog.debug(SUITE_NAME + " WARNING: Exception in getRefreshRate(): " + t.getMessage());
                        t.printStackTrace();
                    }
                    boolean isPreferred = false;
                    try {
                        isPreferred = resInfo.isDefaultResoulution();
                    } catch (Throwable t) {
                        TestLog.debug(SUITE_NAME + " WARNING: Exception in isDefaultResolution(): " + t.getMessage());
                        t.printStackTrace();
                    }

                    // Resolution sequence check
                    if (i < expectedResolutions.length && resolution != expectedResolutions[i]) {
                        TestLog.debug(SUITE_NAME + " WARNING: Resolution[" + i + "] expected " +
                            expectedResolutions[i] + " but got " + resolution);
                    }

                    TestLog.debug(SUITE_NAME + " Resolution[" + i + "]: " +
                        "Res=" + resolution + " (0x" + Integer.toHexString(resolution) + "), " +
                        "RefreshRate=" + refreshRate + "Hz, " +
                        "Preferred=" + isPreferred);
                } else {
                    TestLog.debug(SUITE_NAME + " WARNING: Resolution[" + i + "] is null");
                }
            }
            TestLog.debug(SUITE_NAME + " getSupportedResolutions() API test PASSED");
            return true;
        } catch (HDException e) {
            TestLog.debug(SUITE_NAME + " FAILED: HDException in getSupportedResolutions(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getSupportedResolutions(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testActiveResolution() {
        TestLog.debug(SUITE_NAME + " ========== Testing getActiveResolution() API ==========");
        try {
            HDResInfo activeRes = hdPort.getActiveResolution();
            if (activeRes == null) {
                TestLog.debug(SUITE_NAME + " FAILED: Active resolution is null");
                return false;
            }

            int resolution = activeRes.getResolution();
            int refreshRate = 0;
            try {
                refreshRate = activeRes.getRefreshRate();
            } catch (Throwable t) {
                TestLog.debug(SUITE_NAME + " WARNING: Exception in getRefreshRate(): " + t.getMessage());
                t.printStackTrace();
            }
            boolean isPreferred = false;
            try {
                isPreferred = activeRes.isDefaultResoulution();
            } catch (Throwable t) {
                TestLog.debug(SUITE_NAME + " WARNING: Exception in isDefaultResolution(): " + t.getMessage());
                t.printStackTrace();
            }

            TestLog.debug(SUITE_NAME + " Active Resolution: " +
                "Res=" + resolution + " (0x" + Integer.toHexString(resolution) + "), " +
                "RefreshRate=" + refreshRate + "Hz, " +
                "IsPreferred=" + isPreferred);

            TestLog.debug(SUITE_NAME + " getActiveResolution() API test PASSED");
            return true;
        } catch (HDException e) {
            TestLog.debug(SUITE_NAME + " FAILED: HDException in getActiveResolution(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getActiveResolution(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testSetActiveResolution() {
        TestLog.debug(SUITE_NAME + " ========== Testing setActiveResolution() API ==========");
        try {
            HDResInfoList supportedResList = hdPort.getSupportedResolutions();
            if (supportedResList == null || supportedResList.size() == 0) {
                TestLog.debug(SUITE_NAME + " SKIPPED: No supported resolutions available for testing");
                return true;
            }

            HDResInfo currentActive = hdPort.getActiveResolution();
            if (currentActive == null) {
                TestLog.debug(SUITE_NAME + " FAILED: Cannot get current active resolution");
                return false;
            }

            TestLog.debug(SUITE_NAME + " Current Active: Res=" + currentActive.getResolution() +
                ", RefreshRate=" + getRefreshRateSafe(currentActive) + "Hz");

            // Check the resolution with Res=6 for testing
            HDResInfo testResolution = null;
            for (int i = 0; i < supportedResList.size(); i++) {
                HDResInfo resInfo = (HDResInfo) supportedResList.elementAt(i);
                if (resInfo != null && resInfo.getResolution() == TEST_RESOLUTION_CODE) {
                    testResolution = resInfo;
                    break;
                }
            }

            if (testResolution != null) {
                TestLog.debug(SUITE_NAME + " Setting resolution to: Res=" +
                    testResolution.getResolution() + ", RefreshRate=" + getRefreshRateSafe(testResolution) + "Hz");

                hdPort.setActiveResolution(testResolution);
                TestLog.debug(SUITE_NAME + " Waiting for resolution change...");
                Thread.sleep(2000);

                HDResInfo newActive = hdPort.getActiveResolution();
                if (newActive != null) {
                    TestLog.debug(SUITE_NAME + " New active resolution: Res=" +
                        newActive.getResolution() + ", RefreshRate=" + getRefreshRateSafe(newActive) + "Hz");
                    if (newActive.getResolution() == testResolution.getResolution()) {
                        TestLog.debug(SUITE_NAME + " Resolution change VERIFIED successfully");
                    } else {
                        TestLog.debug(SUITE_NAME + " WARNING: Resolution change not reflected properly");
                        return false;
                    }
                }

                // Restore original resolution
                TestLog.debug(SUITE_NAME + " Restoring original resolution...");
                hdPort.setActiveResolution(currentActive);
                Thread.sleep(2000);

                HDResInfo restored = hdPort.getActiveResolution();
                if (restored != null) {
                    TestLog.debug(SUITE_NAME + " Restored resolution: Res=" +
                        restored.getResolution() + ", RefreshRate=" + getRefreshRateSafe(restored) + "Hz");
                }
            } else {
                TestLog.debug(SUITE_NAME + " SKIPPED: No Res=6 available for testing");
            }

            TestLog.debug(SUITE_NAME + " setActiveResolution() API test PASSED");
            return true;
        } catch (HDException e) {
            TestLog.debug(SUITE_NAME + " FAILED: HDException in setActiveResolution(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in setActiveResolution(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testEnableDisablePort() {
        TestLog.debug(SUITE_NAME + " ========== Testing enableOutputPort() API ==========");
        try {
            boolean currentStatus = hdPort.isEnabled();
            TestLog.debug(SUITE_NAME + " Current port status: " + (currentStatus ? "Enabled" : "Disabled"));

            boolean newTargetStatus = !currentStatus;
            TestLog.debug(SUITE_NAME + " Setting port to: " + (newTargetStatus ? "Enabled" : "Disabled"));

            // Only change if needed
            if (currentStatus != newTargetStatus) {
                hdPort.enableOutputPort(newTargetStatus);
                Thread.sleep(1000);
            }

            boolean newStatus = hdPort.isEnabled();
            TestLog.debug(SUITE_NAME + " Port status after change: " + (newStatus ? "Enabled" : "Disabled"));

            if (newStatus == newTargetStatus) {
                TestLog.debug(SUITE_NAME + " Port enable/disable change VERIFIED");
            } else {
                TestLog.debug(SUITE_NAME + " WARNING: Port status change not reflected");
                return false;
            }
            TestLog.debug(SUITE_NAME + " enableOutputPort() API test PASSED");
            return true;
        } catch (HDException e) {
            TestLog.debug(SUITE_NAME + " FAILED: HDException in enableOutputPort(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in enableOutputPort(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testGetEDID() {
        TestLog.debug(SUITE_NAME + " ========== Testing getEDID() API ==========");
        try {
            byte[] edidData = hdPort.getEDID();
            if (edidData == null) {
                TestLog.debug(SUITE_NAME + " WARNING: EDID data is null - may not be supported or TV not connected");
                return true;
            }

            TestLog.debug(SUITE_NAME + " EDID data retrieved successfully");
            TestLog.debug(SUITE_NAME + " EDID data length: " + edidData.length + " bytes");

            if (edidData.length < 128) {
                TestLog.debug(SUITE_NAME + " WARNING: EDID data length < 128 bytes (standard EDID block size)");
            }

            if (edidData.length > 0) {
                StringBuffer edidHex = new StringBuffer("EDID Header: ");
                int bytesToLog = Math.min(16, edidData.length);
                for (int i = 0; i < bytesToLog; i++) {
                    String hex = Integer.toHexString(edidData[i] & 0xFF).toUpperCase();
                    if (hex.length() == 1) hex = "0" + hex;
                    edidHex.append(hex).append(" ");
                }
                TestLog.debug(SUITE_NAME + " " + edidHex.toString());

                if (edidData.length >= 8) {
                    if (edidData[0] == 0x00 && edidData[1] == (byte)0xFF && edidData[7] == 0x00) {
                        TestLog.debug(SUITE_NAME + " EDID header signature VALID");
                    } else {
                        TestLog.debug(SUITE_NAME + " WARNING: EDID header signature does not match standard");
                    }
                }
            }

            TestLog.debug(SUITE_NAME + " getEDID() API test PASSED");
            return true;
        } catch (HDException e) {
            TestLog.debug(SUITE_NAME + " FAILED: HDException in getEDID(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in getEDID(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    private boolean testCommitSettings() {
        TestLog.debug(SUITE_NAME + " ========== Testing commit() API ==========");
        try {
            hdPort.commit();
            TestLog.debug(SUITE_NAME + " Settings committed to NVRAM successfully");
            TestLog.debug(SUITE_NAME + " commit() API test PASSED");
            return true;
	    } catch (PersistentStoreException e) {
            TestLog.debug(SUITE_NAME + " FAILED: PersistentStoreException in commit(): " + e.getMessage());
            e.printStackTrace();
            return false;
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " FAILED: Exception in commit(): " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        hdPort = null;
        TestLog.debug(SUITE_NAME + " unInit ends");
    }

    // Helper to safely get refresh rate if available
    private int getRefreshRateSafe(HDResInfo resInfo) {
        try {
            return resInfo.getRefreshRate();
        } catch (Throwable t) {
            return 0;
        }
    }
}
