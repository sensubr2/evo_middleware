/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name  :  Parental Lock
 *  File Name               :  TestCase19.java
 *  Author                  :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import java.util.Vector;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
/**
 * High parental event - No parental event - Parental Time Out - High parental
 * event.
 **/

public class TestCase19 extends TestCase {

    private TestCaseParam tcp = null;

    private byte[] password = new byte[4];

    private boolean passwordVerify = false;

    private boolean overrideRestriction = false;

    ServiceSelector serviceSelector = null;

    CAStatusListener listener = null;

    SITableStatListener siListener = null;

    SIManager SI_MGR = SIManager.getInstance();

    boolean multipleCallback = false;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase19: init ");

        tcp = param;

        serviceSelector = new ServiceSelector();

        try {

            serviceSelector.tuneToChannelByIndex(ParameterExtractor
                    .getIntParamValue(tcp, "1stChannelIndex"));

            TestLog.debug("Current Channel Index : "
                    + ParameterExtractor.getIntParamValue(tcp,
                            "1stChannelIndex"));

            TestLog.debug("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());

            password[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD1"));
            password[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD2"));
            password[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD3"));
            password[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "PASSWORD4"));

            passwordVerify = VideoGuardManager.getInstance().verifyPassword(
                    password);

            TestLog.debug("passwordVerify = " + passwordVerify);

            if (passwordVerify) {
                overrideRestriction = VideoGuardManager.getInstance()
                        .overrideUserRestrictions(
                                UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
            } else {
                setResult(FAIL);
            }

            TestLog.debug("overrideRestriction = " + overrideRestriction);

            serviceSelector.tuneToChannelByIndex(ParameterExtractor
                    .getIntParamValue(tcp, "2ndChannelIndex"));

            TestLog.debug("Current Channel Index : "
                    + ParameterExtractor.getIntParamValue(tcp,
                            "2ndChannelIndex"));

            TestLog.debug("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());

            stall(130000);

        } catch (Exception e) {

            TestLog.debug("ERR: General Exception: " + e.getMessage());
            setResult(FAIL);

        }

        return true;

    }

    public void execute() {

        TestLog.debug("Entering TestCase19: execute ");

        try {
            SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK,
                    siListener = new SITableStatListener());

            VideoGuardManager.getInstance().registerCAStatusListener(
                    listener = new CAStatusParentalListener());

            TestLog.debug("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());

            serviceSelector.tuneToChannelByIndex(ParameterExtractor
                    .getIntParamValue(tcp, "3rdChannelIndex"));

            TestLog.debug("Current Channel Index : "
                    + ParameterExtractor.getIntParamValue(tcp,
                            "3rdChannelIndex"));

            TestLog.debug("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());

            stall(10000);

        } catch (Exception e) {

            TestLog.debug("ERR: General Exception: " + e.getMessage());
            setResult(FAIL);

        }
    }

    private class SITableStatListener implements MonitorSITableStatusListener {

        boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false,
                GOT_EIT_PF = false, GOT_EIT_SCH = false;

        public void siTableAquired(int tableID, Vector object) {

            TestLog.debug("SITableAcquired >>> [Table ID : " + tableID + "]");

            if (tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
                GOT_NIT = true;
                TestLog.debug("GOT NIT");
            } else if (tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
                GOT_BAT = true;
                TestLog.debug("GOT BAT");
            } else if (tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
                GOT_SDT = true;
                TestLog.debug("GOT SDT");
            } else if (tableID == MonitorSITableStatusListener.EIT_SCH_TABLE_ID) {
                GOT_EIT_SCH = true;
                TestLog.debug("GOT EIT_SCH");
            } else if (tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
                GOT_EIT_PF = true;
                TestLog.debug("GOT EIT_PF");
            }

            if (GOT_EIT_PF) {
                TestLog.debug("Current Channel Number : "
                        + serviceSelector.getCurrentChannelNumber());
                SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK,
                        siListener);
                siListener = null;
            }
        }
    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            if (multipleCallback != true) {
                TestLog.debug("Got caStatusChange Callback" + notificationType);

                if (notificationType == CANotificationType.CURRENT_EVENT) {
                    TestLog
                            .debug("Got CA Status Change Notification For Current Event");

                    TestLog.debug("Current Channel Number : "
                            + serviceSelector.getCurrentChannelNumber());

                    CAMessage caMsg = caStatus.getCAMessage();

                    TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

                    if (caMsg.getNumber() == caMsg.PARENTAL_RATING_EXCEEDED) {
                        TestLog
                                .debug("Got CA Status as PARENTAL_RATING_EXCEEDED");
                        setResult(PASS);
                        multipleCallback = true;
                        stall(0);
                    } else {
                        TestLog
                                .debug("No CA Status as PARENTAL_RATING_EXCEEDED");
                        setResult(FAIL);
                    }
                } else if (notificationType == CANotificationType.FUTURE_EVENT) {
                    TestLog
                            .debug("Got CA Status Change Notification For Future Event");
                } else {
                    TestLog.debug("No CA Status Change Notification!");
                }
            } else {
                TestLog.debug("ignoring unexpected callBack");
            }
        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase19: unInit");

        try {

            VideoGuardManager.getInstance()
                    .deRegisterCAStatusListener(listener);

        } catch (InvalidParameterException e) {

            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());

        }

        listener = null;

        SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK,
                siListener);
        siListener = null;

        serviceSelector = null;

    }
}
