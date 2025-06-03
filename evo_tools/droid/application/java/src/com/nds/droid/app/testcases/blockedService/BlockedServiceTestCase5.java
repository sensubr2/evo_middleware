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
 *  File Name               :  TestCase5.java
 *  Author                  :  ashwinn
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.blockedService;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.videoguard.CAMessage;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.stream.StreamException;
import java.lang.IllegalArgumentException;
import com.nds.core.ObjectNotCreatedException;
import com.nds.epg.appbase.Locator;

/* Block a channel,tune to it, override pin, tune to an unblocked channel and tune back to blocked channel before time out period :
 CA message as NOT_BLOCKED(clear) : Test case  passed */

public class BlockedServiceTestCase5 extends TestCase implements BlockedServiceParams {

    private TestCaseParam tcp = null;

    ServiceSelector serviceSelector = null;

    CAStatusListener caListener = null;

    ServiceListFactory serviceListFactory = null;

    EPGServiceList epgServiceList = null;

    EPGServiceListFilter epgServiceListFilter = null;

    CompositeServiceFilter compositeServiceFilter = null;

    PersistentStoreManager persistentStoreManager = null;

    DVBService service = null;

    DVBServiceList serviceList = null;

    private boolean overrideRestriction = false;

    private byte[] password = new byte[4];

    boolean passwordVerify = false;
    
    private boolean passed;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase5: init ");

        tcp = param;

        boolean removeAll = false;

        boolean addService = false;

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
                        .debug("epgserviceservicefilter not added to composite filter");
                return false;
            }

            TestLog.debug("Create servicelistfactory");
            serviceListFactory = ServiceListFactory.getInstance();

            TestLog.debug("Get epgservicelist");
            epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);

            persistentStoreManager = PersistentStoreManager.getInstance();

            removeAll = epgServiceList.removeAll();

            if (removeAll)
            {
                TestLog.debug("Removed all blocked channel");
                TestLog.debug("commit");
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
            } 
            else 
            {
                TestLog
                        .debug("Couldnt remove all blocked channels / list is empty");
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

        if (!retValue) 
        {
            return false;
        }
        
        try {
            TestLog.debug("serviceSelector = new ServiceSelector()");
            serviceSelector = new ServiceSelector();

            TestLog.debug("Setting DVBService type DIGITAL_TV_MASK");
            serviceList = (DVBServiceList) serviceSelector
                    .createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

            TestLog.debug("Service list size : " + serviceList.size());
            if (serviceList.size() > 1)
            {
                service = (DVBService) serviceList.elementAt(0);
            }
            else
            {
                TestLog
                        .debug("Service list size is insuffecient. Testcase failed");
                
                return false;
            }

            if (service != null)
            {
                addService = epgServiceList.add(service);
            }

            else
            {
                TestLog.debug("NULL service. Testcase failed");
                
                return false;
            }

            if (addService) 
            {
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                TestLog.debug("Service added to blocked list");
            }
            else
            {
                TestLog.debug("Service not added to blocked list");
                
                return false;
            }

            TestLog.debug("tuneToChannel");
            serviceSelector.tuneToChannel(service.getServiceChannelNumber());
            /*Enter pin after tuning to blocked service*/
            password[0] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "password[0]"));
            password[1] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "password[1]"));
            password[2] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "password[2]"));
            password[3] = (byte) (48 + ParameterExtractor.getIntParamValue(tcp,
                    "password[3]"));

            passwordVerify = VideoGuardManager.getInstance().verifyPassword(
                    password);

            TestLog.debug("passwordVerify = " + passwordVerify);

            if (passwordVerify) 
            {
                overrideRestriction = VideoGuardManager.getInstance()
                        .overrideUserRestrictions(
                                UserRestrictions.BLOCKED_SERVICE_MASK);
            } 
            else
            {
                
                return false;
            }

            if (overrideRestriction)
            {
                TestLog.debug("Override restrictions");
            } 
            else 
            {
                TestLog.debug("OverrideRestrictions failed");
                
                return false;
            }

            TestLog.debug("Current Channel number : "
                    + service.getServiceChannelNumber());

            if (serviceList.size() > 1)
            {
                service = (DVBService) serviceList.elementAt(1);
            }
            else 
            {
                TestLog.debug("Service list insuffecient: Testcase failed");
                
                return false;
            }

            serviceSelector.tuneToChannel(service.getServiceChannelNumber());
            TestLog.debug("Tune to channel "
                    + service.getServiceChannelNumber());
            /*Tune to Unblocked Service and wait for 60s */
            TestLog.debug("Wait for 1 min");
            stall(wait_for_tuning*2);

        } catch (InvalidParameterException e) {
            TestLog.debug("Invalid parameter exception in init");
            retValue = false;
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException in init");
            retValue = false;
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException in init");
            retValue = false;
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException in init");
            retValue = false;
        } catch (StreamException e) {
            TestLog.debug("StreamException in init");
            retValue = false;
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException in init");
            retValue = false;
        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException in init");
            retValue = false;
        } catch (Exception e) {
            TestLog.debug("ERR: General Exception: " + e.getMessage());
            retValue = false;
        }
        return retValue;
    }

    public void execute() {

        TestLog.debug("Entering TestCase5: execute ");

        try {

            service = (DVBService) serviceList.elementAt(0);

            TestLog.debug("Registering CAStatus Listener");
            VideoGuardManager.getInstance().registerCAStatusListener(
                    caListener = new CAStatusBlockedListener());

            serviceSelector.tuneToChannel(service.getServiceChannelNumber());
            TestLog.debug("Tune to channel : "
                    + service.getServiceChannelNumber());
            /*Tune Back to Blocked Service and wait for 30s to obtain required Parameters*/ 
            stall(wait_for_tuning);

        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException in execute");
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException in execute");
        } catch (StreamException e) {
            TestLog.debug("StreamException in execute");
        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException in execute");
        } catch (Exception e) {
            TestLog.debug("ERR: General Exception: " + e.getMessage());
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

            if (caMsg.getNumber() == CAMessage.CLEAR)
            {
                TestLog.debug("CA Status as CLEAR: TestCase Passed");
                passed=true; 
                
            }

        }

    }

    public void unInit() {

        boolean removeAll = false;

        TestLog.debug("Entering TestCase5: unInit");
        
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
                } 
                else
                {
                    TestLog.debug("Couldnt remove all blocked channels");
                }

                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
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
        }

        if (caListener != null)
        {
         
         try {

                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);

              } catch (InvalidParameterException e) {
                 TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
              }
            caListener = null;
        }
       

        TestLog.debug("servicelistfactory = null");
        serviceListFactory = null;

        TestLog.debug("epgservicelistfilter = null");
        epgServiceListFilter = null;

        TestLog.debug("compositeservicelistfilter = null");
        compositeServiceFilter = null;

        TestLog.debug("persistentstoremanager = null");
        persistentStoreManager = null;

        TestLog.debug("End TestCase5");

    }
}
