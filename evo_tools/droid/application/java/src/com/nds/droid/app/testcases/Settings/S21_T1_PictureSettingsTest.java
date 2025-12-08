/*
 *  Copyright (c) 2025 : Synamedia Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Picture Settings
 *  File Name           :  S21_T1_PictureSettingsTest.java
 *  Description         :  L3 Test for Picture Settings using VideoOutputGroup APIs with validation
 *  Author              :  GitHub Copilot
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Settings;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoControl;
import com.nds.epg.system.VideoOutputGroup;
import com.nds.epg.system.DisplayFormatType;
import com.nds.epg.system.Port;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

import java.io.IOException;

public class S21_T1_PictureSettingsTest extends TestCase {

    private static final String SUITE_NAME = "S21_T1_PictureSettingsTest";
    private ServiceSelector serviceSelector = null;
    private VideoControl videoControl = null;
    private VideoOutputGroup[] videoOutputGroups = null;
    private VideoOutputGroup videoOutputGroup = null;

    private static class TestCombination {
        String aspectRatioKey;
        String displayFormatKey;
        int serviceNumber;
        String description;
        int requiredGroupType;
        TestCombination(String aspectRatioKey, String displayFormatKey, int serviceNumber, String description, int requiredGroupType) {
            this.aspectRatioKey = aspectRatioKey;
            this.displayFormatKey = displayFormatKey;
            this.serviceNumber = serviceNumber;
            this.description = description;
            this.requiredGroupType = requiredGroupType;
        }
    }

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(SUITE_NAME + " init start");
        try {
            serviceSelector = new ServiceSelector();
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " [init] Exception: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
            return false;
        }
        TestLog.debug(SUITE_NAME + " init ends");
        return true;
    }

    public void execute() {
        TestLog.debug(SUITE_NAME + " execute starts");

        DroidConfig droidConfig = new DroidConfig();
        try {
            int status = droidConfig.openDroidCfgFile();
            TestLog.debug(SUITE_NAME + " openDroidCfgFile status: " + status);

            int sdServiceNumber = droidConfig.getInteger("SETTINGS", "SD_SERVICE_NUMBER");
            int hdServiceNumber = droidConfig.getInteger("SETTINGS", "HD_SERVICE_NUMBER");

            //Print VideoOutputGroup and port info before running combinations
            videoControl = SystemManager.getInstance().getVideoControl();
            if (videoControl != null) {
                videoOutputGroups = videoControl.getVideoOutputGroups();
                if (videoOutputGroups != null && videoOutputGroups.length > 0) {
                    videoOutputGroup = videoOutputGroups[0];
                    try {
                        int groupType = videoOutputGroup.getGroupType();
                        TestLog.debug(SUITE_NAME + " VideoOutputGroup Type: " + groupType);
                        for (int i = 0; i < videoOutputGroups.length; i++) {
                            TestLog.debug(SUITE_NAME + " Available VideoOutputGroup[" + i + "] Type: " + videoOutputGroups[i].getGroupType());
                        }

                        Port[] ports = videoOutputGroup.getPortsConnected();
                        TestLog.debug(SUITE_NAME + " Ports connected count: " + (ports != null ? ports.length : 0));
                        if (ports != null) {
                            for (int i = 0; i < ports.length; i++) {
                                TestLog.debug(SUITE_NAME + " Port[" + i + "]: " + ports[i]);
                            }
                        }

                        int currentAspectRatio = videoOutputGroup.getCurrentAspectRatio();
                        TestLog.debug(SUITE_NAME + " Current Aspect Ratio: " + currentAspectRatio);

                        int currentDisplayFormat = videoOutputGroup.getCurrentDisplayFormat();
                        TestLog.debug(SUITE_NAME + " Current Display Format: " + currentDisplayFormat);

                        int preferredDisplayFormatValue = videoOutputGroup.getPreferredDisplayFormat();
                        TestLog.debug(SUITE_NAME + " Preferred Display Format: " + preferredDisplayFormatValue);
                    } catch (Exception e) {
                        TestLog.debug(SUITE_NAME + " Exception during pre-test info: " + e.getMessage());
                    }
                }
            }

            TestCombination[] combinations = new TestCombination[] {
                // HDMI/HD/4:3
                new TestCombination("HDMI_HD_4_3_PILLAR_BOX_ASPECT_RATIO", "HDMI_HD_4_3_PILLAR_BOX_DISPLAY_FORMAT", hdServiceNumber, "HDMI HD 4:3 Pillar Box", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD),
                new TestCombination("HDMI_HD_4_3_FIT_TO_SCREEN_ASPECT_RATIO", "HDMI_HD_4_3_FIT_TO_SCREEN_DISPLAY_FORMAT", hdServiceNumber, "HDMI HD 4:3 Fit To Screen", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD),
                new TestCombination("HDMI_HD_4_3_CENTER_CUT_ASPECT_RATIO", "HDMI_HD_4_3_CENTER_CUT_DISPLAY_FORMAT", hdServiceNumber, "HDMI HD 4:3 Center Cut", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD),
                // HDMI/HD/16:9
                new TestCombination("HDMI_HD_16_9_FIT_TO_SCREEN_ASPECT_RATIO", "HDMI_HD_16_9_FIT_TO_SCREEN_DISPLAY_FORMAT", hdServiceNumber, "HDMI HD 16:9 Fit To Screen", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD),
                //[FEATURE_SD_PORT_SUPPORT_START]//
                // Composite/SD/4:3
                new TestCombination("COMPOSITE_SD_4_3_FIT_TO_SCREEN_ASPECT_RATIO", "COMPOSITE_SD_4_3_FIT_TO_SCREEN_DISPLAY_FORMAT", sdServiceNumber, "Composite SD 4:3 Fit To Screen", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD),
                new TestCombination("COMPOSITE_SD_4_3_CENTER_CUT_ASPECT_RATIO", "COMPOSITE_SD_4_3_CENTER_CUT_DISPLAY_FORMAT", sdServiceNumber, "Composite SD 4:3 Center Cut", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD),
                new TestCombination("COMPOSITE_SD_4_3_LETTER_BOX_ASPECT_RATIO", "COMPOSITE_SD_4_3_LETTER_BOX_DISPLAY_FORMAT", sdServiceNumber, "Composite SD 4:3 Letter Box", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD),
                // Composite/SD/16:9
                new TestCombination("COMPOSITE_SD_16_9_PILLAR_BOX_ASPECT_RATIO", "COMPOSITE_SD_16_9_PILLAR_BOX_DISPLAY_FORMAT", sdServiceNumber, "Composite SD 16:9 Pillar Box", VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD)
                //[FEATURE_SD_PORT_SUPPORT_END]//
            };

            boolean allPassed = true;

            for (int i = 0; i < combinations.length; i++) {
                TestCombination combo = combinations[i];
                TestLog.debug(SUITE_NAME + " Running combination: " + combo.description);

                int aspectRatio = droidConfig.getInteger("SETTINGS", combo.aspectRatioKey);
                int displayFormat = droidConfig.getInteger("SETTINGS", combo.displayFormatKey);

                if (!tuneToService(combo.serviceNumber)) {
                    TestLog.debug(SUITE_NAME + " Failed to tune to service: " + combo.serviceNumber);
                    allPassed = false;
                    continue;
                }

                videoControl = SystemManager.getInstance().getVideoControl();
                if (videoControl == null) {
                    TestLog.debug(SUITE_NAME + " VideoControl is null");
                    allPassed = false;
                    continue;
                }

                videoOutputGroups = videoControl.getVideoOutputGroups();
                if (videoOutputGroups == null || videoOutputGroups.length == 0) {
                    TestLog.debug(SUITE_NAME + " No VideoOutputGroups found");
                    allPassed = false;
                    continue;
                }

                // Select the appropriate VideoOutputGroup based on requiredGroupType (HD or SD)
                videoOutputGroup = null;
                for (int j = 0; j < videoOutputGroups.length; j++) {
                    int groupType = videoOutputGroups[j].getGroupType();
                    if (groupType == combo.requiredGroupType) {
                        videoOutputGroup = videoOutputGroups[j];
                        break;
                    }
                }
                if (videoOutputGroup == null) {
                    String typeStr = (combo.requiredGroupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_SD) ? "SD" :
                                     (combo.requiredGroupType == VideoOutputGroup.VIDEO_OUTPUT_GROUP_TYPE_HD) ? "HD" : "Unknown";
                    TestLog.debug(SUITE_NAME + " Required VideoOutputGroup type " + typeStr + " not found, skipping combination");
                    allPassed = false;
                    continue;
                }
                TestLog.debug(SUITE_NAME + " Selected VideoOutputGroup type: " + videoOutputGroup.getGroupType());

                try {
                    videoOutputGroup.setPreferredAspectRatioDisplayFormat(aspectRatio, displayFormat);
                    videoOutputGroup.applyPreferredAspectRatioDisplayFormat();
                    videoOutputGroup.commitSettings();
                } catch (Exception e) {
                    TestLog.debug(SUITE_NAME + " Exception in set/apply/commit: " + e.getMessage());
                    allPassed = false;
                    continue;
                }

                int currentAR = videoOutputGroup.getCurrentAspectRatio();
                int currentDF = videoOutputGroup.getCurrentDisplayFormat();
                if (currentAR != aspectRatio || currentDF != displayFormat) {
                    TestLog.debug(SUITE_NAME + " Combination failed: AR=" + currentAR + ", DF=" + currentDF);
                    allPassed = false;
                    continue;
                }

                TestLog.debug(SUITE_NAME + " Combination passed: " + combo.description);
            }

            droidConfig.closeFile();

            if (allPassed) {
                setResult(PASS);
            } else {
                setResult(FAIL);
            }
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception in execute: " + e.getMessage());
            setResult(FAIL);
        }
        TestLog.debug(SUITE_NAME + " execute ends");
    }

    public void unInit() {
        TestLog.debug(SUITE_NAME + " unInit starts");
        serviceSelector = null;
        videoControl = null;
        videoOutputGroup = null;
        videoOutputGroups = null;
        TestLog.debug(SUITE_NAME + " unInit ends");
    }

    private boolean tuneToService(int serviceNumber) {
        try {
            return serviceSelector.tuneToChannel(serviceNumber);
        } catch (Exception e) {
            TestLog.debug(SUITE_NAME + " Exception while tuning: " + e.getMessage());
            e.printStackTrace();
            return false;
        }
    }
}