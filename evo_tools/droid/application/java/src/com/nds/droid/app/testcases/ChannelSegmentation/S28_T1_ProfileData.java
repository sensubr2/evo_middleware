/* ***************************************************************************
 *  Copyright (c) 2026  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  ChannelSegmentation
 *  File Name           :  S28_T1_ProfileData.java
 *  Author              :  Synamedia
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ChannelSegmentation;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.diagnostics.ChannelSegmentationDiagnosticsInfo;
import com.nds.epg.diagnostics.DiagnosticsManager;

 /*************************************************************************************************
* S28_T1_ProfileData validates below -
*
* Gets the profile data for channel segmentation using diagnostics interface
* If profile data is available checks - ProfileFileName, ProfileVersion, CampaignFilename, CampaignVersion and Applicable Profiles
*
***************************************************************************************************/

public class S28_T1_ProfileData extends TestCase {

    private static final String TEST_NAME = "S28_T1_ProfileData";

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(TEST_NAME + " init()");
        return true;
    }

    public void execute() {
        try {
            ChannelSegmentationDiagnosticsInfo info =
                    DiagnosticsManager.getInstance()
                            .getChannelSegmentationDiagnosticsInfo();

            if (info != null) {
                String profileFileName = info.getProfileFileName();
                int profileVersion = info.getProfileVersion();
                String campaignFilename = info.getCampaignFilename();
                int campaignVersion = info.getCampaignVersion();
                short[] applicableProfiles = info.getApplicableProfiles();

                TestLog.debug(TEST_NAME + " ProfileFileName=" + profileFileName
                        + ", ProfileVersion=" + profileVersion
                        + ", CampaignFilename=" + campaignFilename
                        + ", CampaignVersion=" + campaignVersion
                        + ", ApplicableProfiles="
                        + profilesToString(applicableProfiles));

                boolean valid = profileFileName != null
                        && !"NA".equals(profileFileName)
                        && campaignFilename != null
                        && !"NA".equals(campaignFilename)
                        && isUnsignedShort(profileVersion)
                        && isUnsignedShort(campaignVersion)
                        && applicableProfiles != null
                        && areUnsignedBytes(applicableProfiles);

                setResult(valid ? PASS : FAIL);
            }else{
                TestLog.debug(TEST_NAME + " failed: diagnostics info is null");
                setResult(FAIL);
            }
        } catch (Exception e) {
            TestLog.debug(TEST_NAME + " failed while reading diagnostics: " + e.getMessage());
            e.printStackTrace();
            setResult(FAIL);
        }
    }

    public void unInit() {
        TestLog.debug(TEST_NAME + " unInit()");
    }

    private boolean isUnsignedShort(int value) {
        return value >= 0 && value <= 0xffff;
    }

    private boolean areUnsignedBytes(short[] values) {
        for (int i = 0; i < values.length; i++) {
            if (values[i] < 0 || values[i] > 0xff) {
                return false;
            }
        }
        return true;
    }

    private String profilesToString(short[] values) {
        if (values == null) {
            return "null";
        }
        StringBuffer result = new StringBuffer("[");
        for (int i = 0; i < values.length; i++) {
            if (i > 0) {
                result.append(",");
            }
            result.append(values[i]);
        }
        return result.append("]").toString();
    }
}
