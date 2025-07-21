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
 *  File Name               :  TestCase2.java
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
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.ClientProfile;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.VideoGuardControl;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;

/**
 * Set parental rating to lowest.
 **/

public class TestCase2 extends TestCase {

    private boolean passwordVerify = false;

    VideoGuardControl videoGuardControl = null;

    ServiceSelector serviceSelector = null;

    CAStatusListener listener = null;

    SITableStatListener siListener = null;

    SIManager SI_MGR = SIManager.getInstance();
    
    private boolean isParentalRatingNotificationRecieved = false;
    
    private boolean minParentalRatingSet = false;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase2: init ");
        

        try{    
                    passwordVerify = VideoGuardManager.getInstance()
                            .verifyPassword(ParentalLockSuite.defaultPassword);
                    
                    if (passwordVerify) {
                            
                    videoGuardControl = SystemManager.getInstance().getVideoGuardControl();
                    
                    TestLog.debug("videoGuardControl.getParentalRating =" + videoGuardControl.getParentalRating());

                    if(videoGuardControl.getParentalRating() != ClientProfile.getInstance().getClientMaxParentalRating()){
                        /* set the max parental rating. This is just to ensure parental rating is changed from high to low */
                        videoGuardControl.setParentalRating(ClientProfile.getInstance().getClientMaxParentalRating());

                        SystemManager.getInstance().setVideoGuardControl(videoGuardControl);
                        }
                    }
                    
                    } catch (InvalidParameterException e) {
                                    TestLog.debug("[init()] InvalidParameterException : " + e.getMessage() + e.getMessageId());
                    } catch (PersistentStoreException e) {
                                    TestLog.debug("[init()] PersistentStoreException " + e.getMessage() + e.getExceptionID());
                    } 
                    
                    videoGuardControl = null;
    
        return true;
    }

    public void execute() {

        TestLog.debug("Entering TestCase2: execute ");

        try {
            TestLog.debug("serviceSelector = new ServiceSelector()");
            serviceSelector = new ServiceSelector();

            TestLog.debug("monitorSITableStatus");
            SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK,
                    siListener = new SITableStatListener());

            TestLog.debug("tuneToChannel");
            serviceSelector.tuneToChannel(ParentalLockSuite.highParentalService);

            TestLog.debug("Current Channel : "
                    + ParentalLockSuite.highParentalService);
        } catch (IllegalArgumentException e) {
            TestLog.debug("[execute()] IllegalArgumentException" + e.getMessage());
        } catch (ServiceNotFoundException e) {
            TestLog.debug("[execute()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
        } catch (InvalidLocatorException e) {
            TestLog.debug("[execute()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
        } catch (StreamException e) {
            TestLog.debug("[execute()] StreamException" + e.getMessage() + e.getMessageId());
        }
        stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
    }

    private class SITableStatListener implements MonitorSITableStatusListener {

        boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false,
                GOT_EIT_PF = false, GOT_EIT_SCH = false;

        public void siTableAquired(int tableID, Vector object) {

            TestLog.debug("siTableAquired >>> [Table ID : " + tableID + "]");

            if (tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
                GOT_NIT = true;
                TestLog.debug("[siTableAquired] GOT NIT");
            } else if (tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
                GOT_BAT = true;
                TestLog.debug("[siTableAquired] GOT BAT");
            } else if (tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
                GOT_SDT = true;
                TestLog.debug("[siTableAquired] GOT SDT");
            } else if (tableID == MonitorSITableStatusListener.EIT_SCH_TABLE_ID) {
                GOT_EIT_SCH = true;
                TestLog.debug("[siTableAquired] GOT EIT_SCH");
            } else if (tableID == MonitorSITableStatusListener.EIT_PF_TABLE_ID) {
                GOT_EIT_PF = true;
                TestLog.debug("[siTableAquired] GOT EIT_PF");
            }

            if (GOT_EIT_PF) {

                TestLog.debug("[siTableAquired] Current Channel Number : "
                        + serviceSelector.getCurrentChannelNumber());

                try {
                    /* get the default password from the ParentalLockSuite */
                    TestLog.debug("[siTableAquired] defaultPassword= "+ParentalLockSuite.defaultPassword);
                    
                    passwordVerify = VideoGuardManager.getInstance()
                            .verifyPassword(ParentalLockSuite.defaultPassword);

                    TestLog.debug("[siTableAquired] passwordVerify = " + passwordVerify);

                    if (passwordVerify) {
                        videoGuardControl = SystemManager.getInstance()
                                .getVideoGuardControl();

                        /* set the parental rating to lowest and check for CA message PARENTAL_RATING_EXCEEDED*/
                        TestLog.debug("[siTableAquired] Set the parenatl rating to lowest");
                        videoGuardControl.setParentalRating(0);

                        VideoGuardManager
                                .getInstance()
                                .registerCAStatusListener(
                                        listener = new CAStatusParentalListener());
                        

                        SystemManager.getInstance().setVideoGuardControl(
                                videoGuardControl);
                        
                        minParentalRatingSet = true;
                        
                        stall(EventListHelper.WAIT_FOR_CA_NOTIFICATION);
                    } else {
                        TestLog.debug("[siTableAquired] passwordVerify failed");
                    }
                } catch (InvalidParameterException e) {
                    TestLog.debug("[siTableAquired] InvalidParameterException : " + e.getMessage() + e.getMessageId());
                } catch (PersistentStoreException e) {
                    TestLog.debug("[siTableAquired] PersistentStoreException " + e.getMessage() + e.getExceptionID());
                } 

                TestLog.debug("[siTableAquired] clearSITableStatusMonitor");
                SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK,
                        siListener);
                siListener = null;
            }
        }
    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            if (isParentalRatingNotificationRecieved != true) {
                TestLog.debug("[caStatusChange()] Got caStatusChange Callback" + notificationType);

                if (notificationType == CANotificationType.CURRENT_EVENT) {
                    TestLog
                            .debug("[caStatusChange()] Got CA Status Change Notification For Current Event");

                    TestLog.debug("Current Channel Number : "
                            + serviceSelector.getCurrentChannelNumber());

                    CAMessage caMsg = caStatus.getCAMessage();

                    TestLog.debug("[caStatusChange()] caMsg.getNumber()" + caMsg.getNumber());

                    if (caMsg.getNumber() == caMsg.PARENTAL_RATING_EXCEEDED) {
                        TestLog.debug("[caStatusChange()] Got CA Status as PARENTAL_RATING_EXCEEDED as expected");
                        isParentalRatingNotificationRecieved = true;
                        stall(0);
                    } else {
                        TestLog.debug("[caStatusChange()] No CA Status as PARENTAL_RATING_EXCEEDED");
                    }
                } else if (notificationType == CANotificationType.FUTURE_EVENT) {
                    TestLog.debug("[caStatusChange()] Got CA Status Change Notification For Future Event");
                } else {
                    TestLog.debug("[caStatusChange()] No CA Status Change Notification!");
                }
            } else {
                TestLog.debug("[caStatusChange()] ignoring unexpected callBack");
            }
        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase1: unInit");

        try {
            /* deregister the CA status listener */
            if(listener != null)
            {
                TestLog.debug("[unInit()] deregister CA status listener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);
                listener = null;
            }
            /* deregister the SI status listener */
            if(siListener != null)
            {
                TestLog.debug("[unInit()] deregister SI status listener");
                SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, siListener);
                siListener = null;
            }
            
            if((minParentalRatingSet == true) && (isParentalRatingNotificationRecieved == true)){
                TestLog.debug("[unInit()] min parental rating is set and PARENTAL_RATING_EXCEEDED ca status recieved. Testcase PASS");
                setResult(PASS);
            }
            else{
                TestLog.debug("[unInit()] min parental rating not set or PARENTAL_RATING_EXCEEDED ca status not recieved. Testcase FAIL");
                setResult(FAIL);
            }
                
        } catch (InvalidParameterException e) {
            TestLog.debug("[unInit()] InvalidParameterException : " + e.getMessage() + e.getMessageId());
            setResult(FAIL);
            
        }
        serviceSelector = null;
        videoGuardControl = null;
    }
}

