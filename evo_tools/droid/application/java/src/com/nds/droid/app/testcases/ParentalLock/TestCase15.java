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
 *  File Name               :  TestCase15.java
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
import com.nds.epg.si.SIManager;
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
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;

/**
 * Tune to a service that is both high parental and blocked.
 **/

public class TestCase15 extends TestCase {

    private boolean isCaStatusCorrect = false;

    ServiceSelector         serviceSelector = null;

    CAStatusListener        listener            = null;


    SIManager               SI_MGR          = SIManager.getInstance();

    EventListHelper eventListHelper = new EventListHelper();

    EPGServiceList blockedServiceList;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase15: init ");

            EventListHelper eventListHelper = new EventListHelper();
            try {
                if (eventListHelper.generateBlockedEventList()) {
                    blockedServiceList = eventListHelper.getBlockedServiceList();

                    /* Remove all block channels */
                    boolean removeAll = blockedServiceList.removeAll();
                    if (removeAll) {
                        TestLog.debug("[init()] Removed all blocked channel");
                        PersistentStoreManager persistentStoreManager = PersistentStoreManager.getInstance();
                        TestLog.debug("[init()]commit");
                        persistentStoreManager.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                    } else {
                        TestLog.debug("[init()] Couldnt remove all blocked channels / list is empty");
                        return false;
                    }
                    
                    /* block the high parental service */
                    ServiceSelector serviceSelector = new ServiceSelector();
                    ServiceList serviceList = serviceSelector.getServiceList();
                    int channleIndex = serviceList.findService(ParentalLockSuite.highParentalService);
                    DVBService serviceToBeBlocked = (DVBService) serviceList.elementAt(channleIndex);
                    
                    /* add the service to the block service list and commit */
                    blockedServiceList.add(serviceToBeBlocked);
                    PersistentStoreManager.getInstance().commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                    
                    TestLog.debug("[init()] high perental Service added to blocked list");
                    stall(EventListHelper.WAIT_FOR_CHANGE);
                    
                } else {
                    TestLog.debug("[init()] Generation of blocked service list failed");
                    return false;
                }
            } catch (IllegalArgumentException e) {
                TestLog.info("[init()]  IllegalArgumentException" + e.getMessage());
                return false;
            } catch (NoSuchElementException e) {
                TestLog.info("[init()]  NoSuchElementException" + e.getMessage());
                return false;
            } catch (InvalidParameterException e) {
                TestLog.info("[init()]  InvalidParameterException" + e.getMessage() + e.getMessageId());
                return false;
            } catch (ObjectNotCreatedException e) {
                TestLog.info("[init()]  ObjectNotCreatedException" + e.getMessage() + e.getExceptionID());
                return false;
            } catch (ServiceNotFoundException e) {
                TestLog.info("[init()]  ServiceNotFoundException" + e.getMessage() + e.getMessageId());
                return false;
            } catch (PersistentStoreException e) {
                TestLog.info("[init()]  PersistentStoreException" + e.getMessage() + e.getExceptionID());
                return false;
            }
            return true;
        }

    public void execute() {

        TestLog.debug("Entering TestCase15: execute ");

        serviceSelector = new ServiceSelector();

        /* tune to  high parental service which is blocked*/
        try {
            
            /* register CA status listener */
            VideoGuardManager.getInstance().registerCAStatusListener(
                    listener = new CAStatusParentalListener());
            
            serviceSelector.tuneToChannel(ParentalLockSuite.highParentalService);
            
        } catch (IllegalArgumentException e) {
            TestLog.debug("[execute()] IllegalArgumentException" + e.getMessage());
        } catch (ServiceNotFoundException e) {
            TestLog.debug("[execute()] ServiceNotFoundException" + e.getMessage() + e.getMessageId());
        } catch (InvalidLocatorException e) {
            TestLog.debug("[execute()] InvalidLocatorException" + e.getMessage() + e.getMessageId());
        } catch (StreamException e) {
            TestLog.debug("[execute()] StreamException" + e.getMessage() + e.getMessageId());
        } catch (InvalidParameterException e) {
            TestLog.debug("[execute()] InvalidParameterException" + e.getMessage() + e.getMessageId());
        }

        TestLog.debug("[execute()] Current Channel Number : "
                + ParentalLockSuite.highParentalService);
        
            stall(EventListHelper.WAIT_FOR_TASKS_TO_COMPLETE);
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
                       TestLog.debug("[caStatusChange ()] Got CA Status as CHANNEL_BLOCKED");
                     isCaStatusCorrect = true;
                }
                else
                {
                    TestLog.debug("[caStatusChange()] No CA Status as CHANNEL_BLOCKED");
                }
            }
            else if (notificationType == CANotificationType.FUTURE_EVENT)
            {
                TestLog.debug("[caStatusChange()] Got CA Status Change Notification For Future Event");
            }
            else
            {
                TestLog.debug("[caStatusChange()] No CA Status Change Notification!");
            }
        }
    }

    public void unInit() {

        TestLog.debug("Entering TestCase15: unInit");
        try {
            /* deregister the CA status listener */
            if(listener != null)
            {
                TestLog.debug("[unInit()] deregister CA status listener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(listener);
                listener = null;
            }
            
            /* remove all block services */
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
        } 

        if(serviceSelector != null)
        {
            serviceSelector = null;
        }
        
        blockedServiceList = null;
    }
}

