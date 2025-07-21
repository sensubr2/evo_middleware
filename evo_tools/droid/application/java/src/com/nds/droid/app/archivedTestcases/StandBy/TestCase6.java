package com.nds.droid.app.testcases.StandBy;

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
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   StandBy
 *  File Name               :   TestCase6.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import java.util.Vector;

import com.nds.core.epg.stream.StreamImpl;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;
/*
 * TestCase to tune to any service which has high parental rating that gives PARENTAL_RATING_EXCEEDED pin
 * popup and go to standBy and come back ,then  should be in same channel with PARENTAL_RATING_EXCEEDED
 * Pin popup
 */

public class TestCase6 extends TestCase {

    private TestCaseParam tcp = null;

    VideoGuardControl videoGuardControl = null;

    ServiceSelector serviceSelector = null;

    CAStatusListener listener = null;

    SITableStatListener siListener = null;

    int channelNumber = -1;

    boolean parentalRatingFlag = false;

    boolean monitorSiTableFlag = false;

    boolean caStatusListenerFlag = false;

    boolean finalResult = false;

    int parentalRating = -1;

    SIManager siManager = SIManager.getInstance();

    public boolean init(String SequenceId, TestCaseParam param) {

        boolean retval = true;

        TestLog.debug("Entering TestCase6: init ");

        tcp = param;

        try {
            TestLog.debug("serviceSelector = new ServiceSelector()");
            serviceSelector = new ServiceSelector();

            TestLog.debug("monitorSITableStatus");
            siManager.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK,
                    siListener = new SITableStatListener());

            stall(10000);

            TestLog.debug("tuneToChannelByChannelnumber");
            channelNumber = ParameterExtractor.getIntParamValue(tcp,
                    "CHANNELNUMBER");
            serviceSelector.tuneToChannel(channelNumber);
            TestLog
                    .debug("Current Channel number : "
                            + ParameterExtractor.getIntParamValue(tcp,
                                    "CHANNELNUMBER"));

        } catch (Exception e) {

            TestLog.debug("ERR: General Exception: " + e.getMessage());
            retval = false;
        }
        return retval;

    }

    public void execute() {

        TestLog.debug("Entering TestCase6: execute ");

        if (parentalRatingFlag == true) {
            try {

                if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                    TestLog
                            .debug("1. OPERATING_MODE : "
                                    + SystemManager.getInstance()
                                            .getSTBOperatingMode());
                    StreamImpl currentStream = new StreamImpl();
                    currentStream.stop();
                    SystemManager.getInstance().setSTBOperatingMode(
                            SystemManager.OPERATING_MODE_STANDBY);
                    if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
                        TestLog.debug("2. OPERATING_MODE : "
                                + SystemManager.getInstance()
                                        .getSTBOperatingMode());

                        SystemManager.getInstance().setSTBOperatingMode(
                                SystemManager.OPERATING_MODE_NORMAL);

                        if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                            serviceSelector.tuneToChannel(channelNumber);
                        } else {
                            TestLog.debug("3. OPERATING_MODE : "
                                    + SystemManager.getInstance()
                                            .getSTBOperatingMode());
                            TestLog
                                    .debug("Failed to set the operating mode to normal");
                            setResult(FAIL);
                        }

                        caStatusListenerFlag = false;
                        stall(30000);

                    } else {
                        TestLog.debug("STB is not in StandBy mode");
                        setResult(FAIL);
                    }
                } else {
                    TestLog.debug("STB is not in normal mode");
                    setResult(FAIL);
                }
            } catch (Exception e) {

                TestLog.debug("General Exception");
                setResult(FAIL);

            }
        } else {
            TestLog.debug("No CA Status callback received, failing test case.");
            setResult(FAIL);
        }
    }

    private class SITableStatListener implements MonitorSITableStatusListener {

        boolean GOT_EIT_PF = false;

        public void siTableAquired(int tableID, Vector object) {

            if (monitorSiTableFlag == false) {

                TestLog.debug("SITableAcquired >>> [Table ID : " + tableID
                        + "]");

                if (tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
                    GOT_EIT_PF = true;
                    TestLog.debug("GOT EIT_PF");
                }

                if (GOT_EIT_PF) {

                    TestLog.debug("Current Channel Number : "
                            + serviceSelector.getCurrentChannelNumber());

                    try {
                        TestLog.debug("getting current parental rating:");
                        videoGuardControl = SystemManager.getInstance()
                                .getVideoGuardControl();
                        parentalRating = videoGuardControl.getParentalRating();
                        TestLog.debug("current parental rating:"
                                + parentalRating);

                        TestLog.debug("setting parental rating to zero:");
                        videoGuardControl.setParentalRating(0);
                        SystemManager.getInstance().setVideoGuardControl(
                                videoGuardControl);

                        VideoGuardManager
                                .getInstance()
                                .registerCAStatusListener(
                                        listener = new CAStatusParentalListener());
                        monitorSiTableFlag = true;
                        stall(20000);

                    } catch (InvalidParameterException e) {

                        TestLog.debug("ERR: Invalid Parameter : "
                                + e.getMessage());
                        setResult(FAIL);

                    } catch (PersistentStoreException e) {

                        TestLog.debug("ERR: Persistent Store Error: "
                                + e.getMessage());
                        setResult(FAIL);

                    } catch (Exception e) {

                        TestLog.debug("ERR: General Exception: "
                                + e.getMessage());
                        setResult(FAIL);
                    }
                }

            }
        }

    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            if (caStatusListenerFlag == false) {

                TestLog.debug("Got caStatusChange Callback" + notificationType);
                TestLog.debug("Current Channel Number : "
                        + serviceSelector.getCurrentChannelNumber());
                CAMessage caMsg = caStatus.getCAMessage();
                TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

                if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
                    if (parentalRatingFlag == false) {
                        TestLog
                                .debug("Got CA Status as PARENTAL_RATING_EXCEEDED");
                        caStatusListenerFlag = true;
                        parentalRatingFlag = true;
                    } else {
                        TestLog.debug("TestCase passed");
                        finalResult = true;
                        setResult(PASS);
                        stall(0);
                    }
                }
            }
        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase6: unInit");

        try {
            if (parentalRating != -1) {
                TestLog
                        .debug("setting rating back to original and parentalrating:"
                                + parentalRating);
                videoGuardControl.setParentalRating(parentalRating);
                SystemManager.getInstance().setVideoGuardControl(
                        videoGuardControl);
            }
        } catch (InvalidParameterException e1) {
            TestLog.debug("InvalidParameterException:");
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException:");
        }

        if (!finalResult) {
            TestLog.debug("TestCase Failed ");
            setResult(FAIL);
        }

        if (listener != null) {
            try {
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        listener);

            } catch (InvalidParameterException e) {

                TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());

            }

            listener = null;
        }

        if (serviceSelector != null) {
            serviceSelector = null;
        }

        if (videoGuardControl != null) {
            videoGuardControl = null;
        }

        if (siListener != null) {
            siManager.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK,
                    siListener);
            siListener = null;
        }

    }
}
