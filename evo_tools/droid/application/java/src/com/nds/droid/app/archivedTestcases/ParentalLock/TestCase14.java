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
 *  File Name               :  TestCase14.java
 *  Author                  :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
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
 * From a high parental event go to stand-by mode and come out after parental
 * time-out.
 **/

public class TestCase14 extends TestCase {

    private boolean overrideRestriction = false;
    
    private boolean isCaStatusCorrect = false;

    private boolean passwordVerify = false;

    ServiceSelector serviceSelector = null;

    CAStatusListener listener = null;

    boolean multipleCallback = false;

    private int channelToTune;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase14: init ");


            serviceSelector = new ServiceSelector();

            try {
                
                channelToTune = ParentalLockSuite.highParentalService;
                
                /* tune to a high parental service and wait for parental timeout */
                serviceSelector.tuneToChannel(channelToTune);
                
                TestLog.debug("[init()] Current Channel Number : "
                        + channelToTune);
                
                

                /* get the default password from the ParentalLockSuite */
                TestLog.debug("[init()] defaultPassword= "+ParentalLockSuite.defaultPassword);
                
                passwordVerify = VideoGuardManager.getInstance()
                        .verifyPassword(ParentalLockSuite.defaultPassword);

                TestLog.debug("[init()] passwordVerify = " + passwordVerify);

                if (passwordVerify) {
                    overrideRestriction = VideoGuardManager.getInstance()
                            .overrideUserRestrictions(
                                    UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
                } else {
                    TestLog.debug("[init()] Wrong password");
                    return false;
                }
                TestLog.debug("overrideRestriction = " + overrideRestriction);
                                
            } catch (IllegalArgumentException e) {
                TestLog.debug("[init()]  IllegalArgumentException" + e.getMessage());
                return false;
            } catch (NoSuchElementException e) {
                TestLog.debug("[init()]  NoSuchElementException" + e.getMessage());
                return false;
            } catch (ServiceNotFoundException e) {
                TestLog.debug("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
                return false;
            } catch (InvalidLocatorException e) {
                TestLog.debug("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
                return false;
            } catch (StreamException e) {
                TestLog.debug("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
                return false;
            }
            
            /* Wait for more than 2 minutes for parental lock  time out */
            stall(EventListHelper.WAIT_FOR_PARENTAL_LOCK_TIMEOUT_LIMIT);
            
            return true;
    }

    public void execute() {

        TestLog.debug("Entering TestCase14: execute ");

        TestLog.debug(" Current Event Channe Number : "
                + serviceSelector.getCurrentChannelNumber());

        try {
            VideoGuardManager.getInstance().registerCAStatusListener(
                    listener = new CAStatusParentalListener());
            
            /* Go and come out of stand by. Parental lock must be reset */
            if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                TestLog.debug("[execute()] 1. OPERATING_MODE : "
                        + SystemManager.getInstance()
                                .getSTBOperatingMode());
                TestLog.debug("[execute()] Now STB in Normal Mode");
                StreamManager streamManager = StreamManager
                        .getInstance();
                SystemManager systemManager = SystemManager
                        .getInstance();
                Stream currentStream = streamManager.getStream();
                currentStream.stop();
                systemManager
                        .setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
                if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
                    TestLog.debug("[execute()] Now STB in StandBy Mode");
                    systemManager
                            .setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);

                    if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                        TestLog
                                .debug("[execute()] Now STB come back from StandBy mode to Normal Mode");
                        TestLog
                                .debug("[execute()] registering stream state listner:");
                        serviceSelector.tuneToChannel(channelToTune);
                        stall(EventListHelper.WAIT_FOR_CA_NOTIFICATION);
                    } else {
                        TestLog
                                .debug("[execute()] Failed to set the STB mode to normal");
                    }
                } else {
                    TestLog.debug("[execute()]STB is not in Standby mode. Not proper.");
                }
            } else {
                TestLog.debug("[execute()]STB is already in Standby mode. Not proper.");
            }   
        } catch (InvalidParameterException e) {
            TestLog.debug("[execute()] InvalidParameterException" + e.getMessage() + e.getMessageId());
        } catch (IllegalArgumentException e) {
            TestLog.debug("[execute()] IllegalArgumentException" + e.getMessage());
        } catch (ServiceNotFoundException e) {
            TestLog.debug("[execute()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
        } catch (InvalidLocatorException e) {
            TestLog.debug("[execute()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
        } catch (StreamException e) {
            TestLog.debug("[execute()] StreamException" + e.getMessage() + e.getMessageId());
        } catch (PersistentStoreException e) {
            TestLog.debug("[execute()] StreamException" + e.getMessage() + e.getExceptionID());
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

        TestLog.debug("Entering TestCase14: unInit");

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

        serviceSelector = null;

    }

}
