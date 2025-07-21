/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.                                                   *
 *                                                                           *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L                                     *
 *                                                                           *
 *  The copyright of this document is vested in NDS Ltd. without                         *
 *  whose prior written permission its contents must not be published,adapted                *
 *  or reproduced in any form or disclosed or issued to any third party.                     *
 *****************************************************************************
 *                                                                           *
 *  Project Name            :  NDS Core EPG Engine                                       *
 *  Task/Module Name  :  Parental Lock                                           *
 *  File Name               :  TestCase30.java                                           *
 *  Author                  :  tusharp                                               *
 *                                                                           *
 ****************************************************************************/

package com.nds.droid.app.testcases.ParentalLock;

import java.util.Vector;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.SelfEventPoster;
import com.nds.epg.droid.SelfPostCAEvents;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
/**
 * 
 * CA-OSD-INSERT_CARD
 * 
 **/

public class TestCase30 extends TestCase {

    private TestCaseParam tcp = null;

    CAMessage caMsg = null;

    ServiceSelector serviceSelector = null;

    SelfEventPoster selfEventPoster = null;

    CAStatusListener caStatusListener = null;

    SITableStatListener siListener = null;

    SIManager SI_MGR = SIManager.getInstance();

    boolean multipleCallback = false;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase30: init ");

        tcp = param;

        return true;

    }

    public void execute() {

        TestLog.debug("Entering TestCase30: execute ");

        try {
            serviceSelector = new ServiceSelector();

            SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK,
                    siListener = new SITableStatListener());

            serviceSelector.tuneToChannelByIndex(ParameterExtractor
                    .getIntParamValue(tcp, "ChannelIndex"));

            TestLog.debug("Current Channel Index : "
                    + ParameterExtractor.getIntParamValue(tcp, "ChannelIndex"));

            TestLog.debug("Before calling wait for 20 seconds");

            stall(20000);

            TestLog.debug("After calling wait for 20 seconds");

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

                try {

                    VideoGuardManager.getInstance().registerCAStatusListener(
                            caStatusListener = new CAStatusParentalListener());

                    selfEventPoster = new SelfEventPoster();

                    selfEventPoster
                            .post(SelfPostCAEvents.SELF_POST_CA_INSERT_CARD);

                    TestLog.debug("Before calling wait for 10 seconds");

                    stall(10000);

                    TestLog.debug("After calling wait for 10 seconds");
                } catch (Exception e) {

                    TestLog.debug("ERR: General Exception: " + e.getMessage());
                    setResult(FAIL);

                }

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

                    caMsg = caStatus.getCAMessage();

                    TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

                    if (caMsg.getNumber() == caMsg.INSERT_CARD) {
                        TestLog.debug("Got CA Status as INSERT_CARD");
                        setResult(PASS);
                        multipleCallback = true;
                        stall(0);
                    } else {
                        TestLog.debug("No CA Status as INSERT_CARD");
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

        TestLog.debug("Entering TestCase30: unInit");

        try {

            VideoGuardManager.getInstance().deRegisterCAStatusListener(
                    caStatusListener);

        } catch (InvalidParameterException e) {

            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());

        }

        caStatusListener = null;

        SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK,
                siListener);
        siListener = null;

        serviceSelector = null;

        selfEventPoster = null;

        caMsg = null;
    }
}
