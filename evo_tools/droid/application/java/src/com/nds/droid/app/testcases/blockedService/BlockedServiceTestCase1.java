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
 *  Task/Module Name  :  Blocked service
 *  File Name               :  TestCase1.java
 *  Author                  :  ashwinn
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.blockedService;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.SIManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.CompositeServiceFilter;

import com.nds.epg.system.persistentstore.PersistentStoreManager;

import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;

import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.stream.StreamException;
import java.lang.IllegalArgumentException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.epg.appbase.Locator;

/* Block a channel and tune to it : If CA Notification as Blocked : Pass */

public class BlockedServiceTestCase1 extends TestCase implements BlockedServiceParams {

    ServiceSelector serviceSelector = null;

    CAStatusListener caListener = null;

    SIManager siManager = SIManager.getInstance();

    ServiceListFactory serviceListFactory = null;

    EPGServiceList epgServiceList = null;

    EPGServiceListFilter epgServiceListFilter = null;

    CompositeServiceFilter compositeServiceFilter = null;

    PersistentStoreManager persistentStoreManager = null;

    DVBService service = null;

    DVBServiceList serviceList = null;
    
    private boolean passed;
    
    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase1: init ");

        boolean removedAll = false;

        boolean isAdded = false;

        boolean retValue = true;
       
        try {

            TestLog.debug("Creating epgservicelistfilter");
            epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();

            TestLog.debug("Setting networktype broadcaster network");
            epgServiceListFilter
                    .setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

            TestLog.debug("Setting List type AUTO");
            epgServiceListFilter
                    .setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

            TestLog.debug("Set block");
            epgServiceListFilter.setBlock(EPGServiceListFilter.BLOCK);

            TestLog.debug("Create composite filter");
            compositeServiceFilter = CompositeServiceFilter
                    .getCompositeServiceFilter();

            TestLog.debug("Add epgserviceservicefilter to composite filter");
            isAdded = compositeServiceFilter.add(epgServiceListFilter);

            if (!isAdded)
            {
                TestLog
                        .debug("epgservicefilter not added to compositeservicefilter");
                return false;
                
            }

            TestLog.debug("Create servicelistfactory");
            serviceListFactory = ServiceListFactory.getInstance();

            TestLog.debug("Get epgservicelist");
            epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);

            persistentStoreManager = PersistentStoreManager.getInstance();

            removedAll = epgServiceList.removeAll();

            if (removedAll)
            {
                TestLog.debug("Removed all blocked channel");
                TestLog.debug("commit");
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
            } 
            else
            {
                TestLog.debug("Couldnt remove all blocked channels");
                return false;
                
            }
       
        } catch (InvalidParameterException e) {
            TestLog.debug("Invalid parameter exception in init");
            retValue = false;
            
        } catch (ObjectNotCreatedException e) {
            TestLog.debug("ObjectNotCreatedException in init");
            retValue = false;
            
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException in init");
            retValue = false;
            
        }
       
      
         return retValue;
    }

    public void execute() {

        boolean serviceAdded = false;

        TestLog.debug("Entering TestCase1: execute ");

        try {
            TestLog.debug("serviceSelector = new ServiceSelector()");
            serviceSelector = new ServiceSelector();

            TestLog.debug("Setting DVBService type DIGITAL_TV_MASK");
            serviceList = (DVBServiceList) serviceSelector
                    .createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

            TestLog.debug("Service list size : " + serviceList.size());
            if (serviceList.size() > 0)
            {
                service = (DVBService) serviceList.elementAt(0);
            }
            else 
            {
                TestLog.debug("Service lit is empty. Testcase failed");
                
            }

            if (service != null)
            {
                serviceAdded = epgServiceList.add(service);
            }
            else 
            {
                TestLog.debug("NULL service. Testcase failed");
                
            }
            
            if (serviceAdded)
            {
                TestLog.debug("Service added to blocked list");
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);

                TestLog.debug("tuneToChannel");
                serviceSelector
                        .tuneToChannel(service.getServiceChannelNumber());

                VideoGuardManager.getInstance().registerCAStatusListener(
                        caListener = new CAStatusBlockedListener());

                TestLog.debug("Current Channel number : "
                        + service.getServiceChannelNumber());
                /*wait for 30s after tuning to obtain required parameters*/
                TestLog.debug("wait(30000)");
                stall(wait_for_tuning);
            }
            else 
            {
                TestLog.debug("Service not added to blocked list");
                
            }
        
        } catch (InvalidParameterException e) {
            TestLog.debug("Invalid parameter exception in execute");
            
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException in execute");
            
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException in execute");
            
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException in execute");
            
        } catch (StreamException e) {
            TestLog.debug("StreamException in execute");
            
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException in execute");
            
        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException in execute");
            
        } catch (Exception e) {
            TestLog.debug("ERR: General Exception in execute: "
                    + e.getMessage());
            
        }
    }

    public class CAStatusBlockedListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            TestLog.info("Got caStatusChange Callback" + notificationType);

            TestLog.info("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());

            CAMessage caMsg = caStatus.getCAMessage();

            TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

            if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED)
            {
                TestLog.logResult("Got CA Status as CHANNEL_BLOCKED");
                TestLog.debug("Testcase passed");
                passed=true;
                
            }

        }

    }

    public void unInit() {

        boolean removeAll = false;

        TestLog.debug("Entering TestCase1: unInit");
        
        if(passed==true)
        {
            setResult(PASS);
        }
        else
        {
            setResult(FAIL);
        }

        try {

            if (epgServiceList != null) 
            {
                removeAll = epgServiceList.removeAll();

                if (removeAll)
                {
                    TestLog.debug("Removed all blocked channel");
                    persistentStoreManager
                            .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                } 
                else 
                {
                    TestLog.debug("Couldnt remove all blocked channels");
                }

            }

        } catch (PersistentStoreException e) {
          TestLog.debug("PersistentStoreException in uninit");
        } catch (InvalidParameterException e) {
          TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
        }

        if (epgServiceList != null) 
        {
            TestLog.debug("Destroying EPG service list");
            epgServiceList.destroy();
            epgServiceList = null;
        }

        if (caListener != null) 
        {
            try {
                TestLog.debug("Deregistering CAStatusListener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);

                }catch (InvalidParameterException e) {
                 TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
                }
            caListener = null;
        }

        TestLog.debug("simanager = null");
        siManager = null;

        TestLog.debug("servicelistfactory = null");
        serviceListFactory = null;

        TestLog.debug("epgservicelistfilter = null");
        epgServiceListFilter = null;

        TestLog.debug("compositeservicelistfilter = null");
        compositeServiceFilter = null;

        TestLog.debug("persistentstoremanager = null");
        persistentStoreManager = null;

        TestLog.debug("End TestCase1");

    }
}
