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
 *  File Name               :  TestCase10.java
 *  Author                  :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;

import java.util.NoSuchElementException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CANotificationType;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;

/**
 * Tune to blocked event from a high parental event after parental time-out.
 **/

public class TestCase10 extends TestCase {

    private boolean         passwordVerify      = false;

    private boolean         overrideRestriction = false;
    
    ServiceSelector         serviceSelector     = null;

    CAStatusListener        listener                = null;

    private EPGServiceList blockedServiceList;
    
    boolean                 isCaStatusCorrect = false;
    
    EventListHelper eventListHelper = null;

    public boolean init(String SequenceId, TestCaseParam param) {
        
    TestLog.debug("Entering TestCase10: init ");
    
        eventListHelper = new EventListHelper();
        try {
            if (eventListHelper.generateBlockedEventList()) {
                blockedServiceList = eventListHelper.getBlockedServiceList();

                /* Get the block service list before removal */
                TestLog.debug("[init()]: blockedServiceList size before removal:" +blockedServiceList.size());
                
                /* remove all block channels */
                boolean removeAll = blockedServiceList.removeAll();
                if (removeAll) {
                    TestLog.debug("[init()] Removed all blocked channel");
                    TestLog.debug("[init()] commit");
                    PersistentStoreManager persistentStoreManager = PersistentStoreManager
                            .getInstance();
                    persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                } else {
                    TestLog.debug("[init()] Couldnt remove all blocked channels / list is empty");
                    return false;
                }
                
                /* Get the block service list after removal */
                if (eventListHelper.generateBlockedEventList()) {
                    EPGServiceList blockedServiceList2 = eventListHelper.getBlockedServiceList();
                    TestLog.debug("[init()]: blockedServiceList size after removal:" +blockedServiceList2.size());
                }   
                
                /* Add a service to the block channel list*/

                TestLog.debug("[init()] Add a service to the blocked list");
                ServiceSelector serviceSelector = new ServiceSelector();
                ServiceList serviceList = serviceSelector.getServiceList();
                int channleIndex = serviceList.findService(ParentalLockSuite.blockService);
                DVBService highParentalService = (DVBService) serviceList.elementAt(channleIndex);
                blockedServiceList.add(highParentalService);
                PersistentStoreManager.getInstance().commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                TestLog.debug("[init()] Service added to blocked list");
            } else {
                TestLog.debug("[init()] Generation of blocked service list failed");
            }
            
            /* tune to a high parental service and wait for parental timeout */
            serviceSelector = new ServiceSelector();

            serviceSelector.tuneToChannel(ParentalLockSuite.highParentalService);

            TestLog.logResult("[init()] Current Channel Number : "
                    + ParentalLockSuite.highParentalService);

            /* get the default password from the ParentalLockSuite */
            TestLog.debug("[init()] defaultPassword= "+ParentalLockSuite.defaultPassword);
            
            passwordVerify = VideoGuardManager.getInstance()
                    .verifyPassword(ParentalLockSuite.defaultPassword);

            TestLog.debug("[init()] passwordVerify = " + passwordVerify);

            if(passwordVerify)
            {
                overrideRestriction = VideoGuardManager.getInstance().overrideUserRestrictions(UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
            }
            else
            {
                return false;
            }

            TestLog.debug("overrideRestriction = " + overrideRestriction);
            
        } catch (IllegalArgumentException e) {
            TestLog.debug("[init()] IllegalArgumentException" + e.getMessage());
            return false;
        } catch (NoSuchElementException e) {
            TestLog.debug("[init()]  NoSuchElementException" + e.getMessage());
            return false;
        } catch (InvalidParameterException e) {
            TestLog.debug("[init()] InvalidParameterException" + e.getMessage() + e.getMessageId());
            return false;
        } catch (ObjectNotCreatedException e) {
            TestLog.debug("[init()] ObjectNotCreatedException" + e.getMessage() + e.getExceptionID());
            return false;
        } catch (ServiceNotFoundException e) {
            TestLog.debug("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
            return false;
        } catch (PersistentStoreException e) {
            TestLog.debug("[init()] PersistentStoreException" + e.getMessage() + e.getExceptionID());
            return false;
        } catch (InvalidLocatorException e) {
            TestLog.debug("[init()]  InvalidLocatorException" + e.getMessage() + e.getMessageId());
            return false;
        } catch (StreamException e) {
            TestLog.debug("[init()] StreamException" + e.getMessage() + e.getMessageId());
            return false;
        }
        
        /* Wait for more than 2 minutes for parental lock  time out */
        stall(EventListHelper.WAIT_FOR_PARENTAL_LOCK_TIMEOUT_LIMIT);
        
        return true;
       }

    public void execute() {

        TestLog.fwLog("Entering TestCase10: execute ");

        TestLog.debug("[execute()] Current Channel Number() : " + serviceSelector.getCurrentChannelNumber());
        
                try {
                    VideoGuardManager.getInstance().registerCAStatusListener(listener = new CAStatusParentalListener());
                    
                    /* tune to a block channel */   
                    serviceSelector.tuneToChannel(ParentalLockSuite.blockService);

                    TestLog.debug("[execute()] Current Channel Number : "
                            + ParentalLockSuite.blockService);

                    stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
                    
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
                }
    }

    public class CAStatusParentalListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
            Locator eventLocator, int notificationType){
            TestLog.debug("[caStatusChange()] Got caStatusChange  Callback" + notificationType);

            if (notificationType == CANotificationType.CURRENT_EVENT)
            {   
                TestLog.debug("[caStatusChange()] Got CA Status Change Notification For Current Event");

                TestLog.debug("[caStatusChange()] Current Channel Number : " + serviceSelector.getCurrentChannelNumber());

                CAMessage caMsg = caStatus.getCAMessage();

                TestLog.debug("[caStatusChange()] caMsg.getNumber()" + caMsg.getNumber());
                
                if(caMsg.getNumber() == caMsg.CHANNEL_BLOCKED)
                {
                    TestLog.debug("[caStatusChange()] Got CA Status as CHANNEL_BLOCKED");
                    isCaStatusCorrect = true;   
                }
                else
                {
                    TestLog.debug("[caStatusChang()] No CA Status as CHANNEL_BLOCKED");
                }

            }
            else if (notificationType == CANotificationType.FUTURE_EVENT)
            {
                TestLog.debug("[caStatusChange()] No CA Status Change Notification For Future Event");              
            }
            else
            {
                TestLog.debug("[caStatusChange()] No CA Status Change Notification!");          
            }
        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase10: unInit");
        try {
            /* deregister the CA status listener */
            if(listener != null)
            {
                TestLog.debug("[unInit()] deregister CA status listener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);
                listener = null;
            }
            
            /* remove all block services */
            
            /* Get the block service list before removal */
            TestLog.debug("[init()]: blockedServiceList size before removal:" +blockedServiceList.size());
            
            if (blockedServiceList != null) {
                boolean removeStatus = blockedServiceList.removeAll();
                if (removeStatus) {
                    TestLog.debug("[unInit()] Removed all blocked channel");
                        PersistentStoreManager.getInstance().commit(
                                EPGServiceList.LIST_CATEGORY_BLOCK);
                    } else {
                    TestLog.debug("[unInit()] Couldnt remove all blocked channels");
                }
            }
            
            /* Get the block service list after removal */
            if (eventListHelper.generateBlockedEventList()) {
                EPGServiceList blockedServiceList2 = eventListHelper.getBlockedServiceList();
                TestLog.debug("[uninit()]: blockedServiceList size after removal:" +blockedServiceList2.size());
            }   
            
            if(isCaStatusCorrect){
                TestLog.debug("[unInit()] CHANNEL_BLOCKED ca status recieved. Testcase PASS");
                setResult(PASS);
            }
            else{
                TestLog.debug("[unInit()] CHANNEL_BLOCKED ca status not recieved. Testcase FAIL");
                setResult(FAIL);
            }
            
        }   catch (InvalidParameterException e) {
            TestLog.debug("[unInit()] InvalidParameterException"
                    +e.getMessage());
            setResult(FAIL);
        }catch (PersistentStoreException e) {
            TestLog.debug("[unInit()] PersistentStoreException"
                    +e.getMessage());
            setResult(FAIL);
        } catch (ObjectNotCreatedException e) {
            TestLog.debug("[unInit()] PersistentStoreException"
                    +e.getMessage());
            setResult(FAIL);
        } 

        if(serviceSelector != null)
        {
            serviceSelector = null;
        }
    }
}

