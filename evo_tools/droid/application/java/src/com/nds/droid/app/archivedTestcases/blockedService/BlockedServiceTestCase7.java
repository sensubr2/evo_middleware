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
 *  File Name               :  TestCase7.java
 *  Author                  :  ashwinn
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.blockedService;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;

/* Block a channel, tune to it, override pin, wait for timeout period, go to standby and come back : 
 Ca Message as BLOCKED : TestCase passed */

public class BlockedServiceTestCase7 extends TestCase implements BlockedServiceParams {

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

    private boolean passwordVerify = false;

    private byte[] password = new byte[4];
    
    private int channelTobetuned;

    private boolean blockstat;
     
    private boolean passed;
    
    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase7: init ");

        tcp = param;

        boolean removeAll = false;

        boolean addService = false;

        boolean isAdded = false;

        boolean retValue = true;

        try {
            TestLog.logResult("Creating epgservicelistfilter");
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
            }

            TestLog.debug("serviceSelector = new ServiceSelector()");
            serviceSelector = new ServiceSelector();

            TestLog.debug("Setting DVBService type DIGITAL_TV_MASK");
            serviceList = (DVBServiceList) serviceSelector
                    .createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

            TestLog.debug("Service list size : " + serviceList.size());
            if (serviceList.size() > 0) 
            {
                service = (DVBService) serviceList.elementAt(0);
                channelTobetuned = service.getServiceChannelNumber();
            }
            else 
            {
                TestLog.debug("Service lit is empty. Testcase failed");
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

        
        } catch (InvalidParameterException e) {
            TestLog.debug("Invalid parameter exception in execute");
            retValue = false;
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException in execute");
            retValue = false;
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException in execute");
            retValue = false;
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException in execute");
            retValue = false;
        } catch (StreamException e) {
            TestLog.debug("StreamException in execute");
            retValue = false;
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException in execute");
            retValue = false;
        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException in execute");
            retValue = false;
        } catch (ObjectNotCreatedException e) {
            TestLog.debug("ObjectNotCreatedException in init");
            retValue = false;
        } catch (Exception e) {
            TestLog.debug("ERR: General Exception: " + e.getMessage());
            retValue = false;
        }
        return retValue;
    }

    public void execute() {

        TestLog.debug("Entering TestCase7: execute ");

        TestLog.debug("Current Channel Number : "
                + serviceSelector.getCurrentChannelNumber());
        try {

            TestLog.debug("OPERATING_MODE : "
                    + SystemManager.getInstance().getSTBOperatingMode());
            StreamManager streamManager = StreamManager.getInstance();
            SystemManager systemManager = SystemManager.getInstance();
            /*Put the box in Standby mode*/
            if (SystemManager.getInstance().getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL)
            {
                Stream currentStream = streamManager.getStream();
                currentStream.stop();
                systemManager
                        .setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
                if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY)
                {
                    TestLog.debug("Now STB in StandBy Mode");
                    systemManager
                            .setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);

                    if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL)
                    {
                        TestLog
                                .debug("Now STB come back from StandBy mode to Normal Mode");
                        TestLog.debug("registering stream state listner:");
                        VideoGuardManager
                                .getInstance()
                                .registerCAStatusListener(
                                        caListener = new CAStatusBlockedListener());
                        serviceSelector.tuneToChannel(channelTobetuned);
                        stall(wait_for_tuning);
                    } 
                    else 
                    {
                        TestLog.debug("Failed to set the STB mode to normal");
                        
                    }

            }
            else
            {
                TestLog.debug("Operating mode not normal");
                
            }
          }
        } catch (Exception e) {
           TestLog.debug("ERR: General Exception: " + e.getMessage());
        }

    }

    public class CAStatusBlockedListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            TestLog.logResult("Got caStatusChange Callback" + notificationType);

            TestLog.logResult("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());

            CAMessage caMsg = caStatus.getCAMessage();
            TestLog.debug("caMsg="+caMsg);
            TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

            if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED)
            {
                blockstat=true;
                /*Enter Pin after obtaining blocked Status*/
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

            TestLog.debug("overrideRestriction = " + overrideRestriction);
        }
        else 
        {
            TestLog.debug("Invalid Password : Testcase failed");
            
            
        }
        /*Wait Until Time out Duration*/
        TestLog.debug("wait(130000)");
        stall(time_out_duration);
          if(blockstat==true && caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED )
          { 
              TestLog.debug("Testcase passed");
              passed=true;
              
          }
        
        }

      }

    }

    public void unInit() {

        boolean removeAll = false;

        TestLog.debug("Entering TestCase7: unInit");
        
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
        }

        if (caListener != null) 
        {
         try {
                TestLog.debug("Deregistering CAstautusListener");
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

        TestLog.debug("End TestCase7");

    }
}
