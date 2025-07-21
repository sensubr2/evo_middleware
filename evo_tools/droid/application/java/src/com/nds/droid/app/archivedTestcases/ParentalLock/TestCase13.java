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
 *  File Name               :  TestCase13.java
 *  Author                  :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import java.util.Vector;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;

/**
 * From a high parental event go to stand-by mode and come out with-in parental
 * time-out.
 **/

public class TestCase13 extends TestCase {

    private boolean overrideRestriction = false;
    
    boolean isCaStatusCorrect = false;

    private boolean passwordVerify = false;

    ServiceSelector serviceSelector = null;

    CAStatusListener listener = null;

    SITableStatListener siListener = null;

    SIManager SI_MGR = SIManager.getInstance();

    boolean multipleCallback = false;

    private int channelToTune;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase13: init ");
        return true;
    }

    public void execute() {

        TestLog.debug("Entering TestCase13: execute ");

            serviceSelector = new ServiceSelector();

            SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK,
                    siListener = new SITableStatListener());
            channelToTune = ParentalLockSuite.highParentalService;
            
            TestLog.debug("Current Channel Number high parental: "
                    + channelToTune);

            try {
                serviceSelector.tuneToChannel(channelToTune);
            } catch (IllegalArgumentException e) {
                TestLog.debug("[execute()] IllegalArgumentException" + e.getMessage());
            } catch (ServiceNotFoundException e) {
                TestLog.debug("[execute()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
            } catch (InvalidLocatorException e) {
                TestLog.debug("[execute()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
            } catch (StreamException e) {
                TestLog.debug("[execute()] StreamException" + e.getMessage() + e.getMessageId());
            }

            

            /* get the default password from the ParentalLockSuite */
            TestLog.debug("[execute()] defaultPassword= "+ParentalLockSuite.defaultPassword);
            
            passwordVerify = VideoGuardManager.getInstance()
                    .verifyPassword(ParentalLockSuite.defaultPassword);

            TestLog.debug("[execute()] passwordVerify = " + passwordVerify);

            if (passwordVerify) {
                overrideRestriction = VideoGuardManager.getInstance()
                        .overrideUserRestrictions(
                                UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
            } else {
                TestLog.debug("[execute()] passwordVerify failed ");
            }

            TestLog.debug("overrideRestriction = " + overrideRestriction);

            stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
    }

    private class SITableStatListener implements MonitorSITableStatusListener {

        boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false,
                GOT_EIT_PF = false, GOT_EIT_SCH = false;

        public void siTableAquired(int tableID, Vector object) {

            TestLog.debug("siTableAquired >>> [Table ID : " + tableID + "]");

            if (tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
                GOT_NIT = true;
                TestLog.debug("[siTableAquired()] GOT NIT");
            } else if (tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
                GOT_BAT = true;
                TestLog.debug("[siTableAquired()] GOT BAT");
            } else if (tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
                GOT_SDT = true;
                TestLog.debug("[siTableAquired()] GOT SDT");
            } else if (tableID == MonitorSITableStatusListener.EIT_SCH_TABLE_ID) {
                GOT_EIT_SCH = true;
                TestLog.debug("[siTableAquired()] GOT EIT_SCH");
            } else if (tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
                GOT_EIT_PF = true;
                TestLog.debug("[siTableAquired()] GOT EIT_PF");
            }

            if (GOT_EIT_PF) {

                    try {
                        VideoGuardManager.getInstance().registerCAStatusListener(
                                listener = new CAStatusParentalListener());
                        
                        /* Go and come out of stand by. Parental lock must be reset */
                        if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                            TestLog.debug("[siTableAquired()] 1. OPERATING_MODE : "
                                    + SystemManager.getInstance()
                                            .getSTBOperatingMode());
                            TestLog.debug("[siTableAquired()] Now STB in Normal Mode");
                            StreamManager streamManager = StreamManager
                                    .getInstance();
                            SystemManager systemManager = SystemManager
                                    .getInstance();
                            Stream currentStream = streamManager.getStream();
                            currentStream.stop();
                            systemManager
                                    .setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
                            if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
                                TestLog.debug("[siTableAquired()] Now STB in StandBy Mode");
                                systemManager
                                        .setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);

                                if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                                    TestLog
                                            .debug("[siTableAquired()] Now STB come back from StandBy mode to Normal Mode");
                                    TestLog
                                            .debug("[siTableAquired()] registering stream state listner:");
                                    serviceSelector.tuneToChannel(channelToTune);
                                    stall(EventListHelper.WAIT_FOR_CA_NOTIFICATION);
                                } else {
                                    TestLog
                                            .debug("[siTableAquired()] Failed to set the STB mode to normal");
                                }
                            } else {
                                TestLog.debug("[siTableAquired()]STB is not in Standby mode. Not proper.");
                            }
                        } else {
                            TestLog.debug("[siTableAquired()]STB is already in Standby mode. Not proper.");
                        }   
                    } catch (InvalidParameterException e) {
                        TestLog.debug("[siTableAquired()] InvalidParameterException" + e.getMessage() + e.getMessageId());
                    } catch (IllegalArgumentException e) {
                        TestLog.debug("[siTableAquired()] IllegalArgumentException" + e.getMessage());
                    } catch (ServiceNotFoundException e) {
                        TestLog.debug("[siTableAquired()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
                    } catch (InvalidLocatorException e) {
                        TestLog.debug("[siTableAquired()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
                    } catch (StreamException e) {
                        TestLog.debug("[siTableAquired()] StreamException" + e.getMessage() + e.getMessageId());
                    } catch (PersistentStoreException e) {
                        TestLog.debug("[siTableAquired()] StreamException" + e.getMessage() + e.getExceptionID());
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
                TestLog.debug("[caStatusChange()] Got caStatusChange  Callback" + notificationType);

                if (notificationType == CANotificationType.CURRENT_EVENT) {
                    TestLog
                            .debug("[caStatusChange()] Got CA Status Change Notification For Current Event");

                    TestLog.debug("[caStatusChange()] Current Channel Number : "
                            + serviceSelector.getCurrentChannelNumber());

                    CAMessage caMsg = caStatus.getCAMessage();

                    TestLog.debug("[caStatusChange()] caMsg.getNumber()" + caMsg.getNumber());

                    if (caMsg.getNumber() == caMsg.PARENTAL_RATING_EXCEEDED) {
                        TestLog.debug("[caStatusChange ()] Got CA Status as PARENTAL_RATING_EXCEEDED");
                        isCaStatusCorrect = true;
                        multipleCallback = true;
                        stall(0);
                    } else {
                        TestLog
                                .debug("[caStatusChange()] No CA Status as PARENTAL_RATING_EXCEEDED. Not expected.");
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

        TestLog.debug("Entering TestCase13: unInit");

        try {
            VideoGuardManager.getInstance()
                    .deRegisterCAStatusListener(listener);
            if(isCaStatusCorrect){
                TestLog.debug("[unInit()] PARENTAL_RATING_EXCEEDED ca status recieved. Testcase PASS");
                setResult(PASS);
            }
            else{
                TestLog.debug("[unInit()] PARENTAL_RATING_EXCEEDED ca status not recieved. Testcase FAIL");
                setResult(FAIL);
            }
        } catch (InvalidParameterException e) {
            TestLog.debug("[unInit()] IInvalidParameterException: " + e.getMessage() + e.getMessageId());
            setResult(FAIL);
        }

        listener = null;

        SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK,
                siListener);
        siListener = null;

        serviceSelector = null;

    }
}
