package com.nds.droid.app.testcases.StandBy;

/* ***************************************************************************
 s *  Copyright (c) 2009  : NDS Ltd.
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
 *  File Name               :   TestCase5.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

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
import com.nds.epg.si.SIManager;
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

/*Testcase to block a channel and tune to that channel, it will give 
 a BLOCKED CHANNEL PIN pop up,override the PIN, Go to StandBy and come back. It should be in same channel with BLOCKED CHANNEL PIN pop up.*/

public class TestCase5 extends TestCase {

    private TestCaseParam tcp = null;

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

    private boolean overrideRestriction = false;

    private boolean passwordVerify = false;

    private byte[] password = new byte[4];

    boolean operatingModeSet = false;

    private int channelNumber = -1;

    private SystemManager systemManager = SystemManager.getInstance();

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("Entering TestCase5: init ");

        tcp = param;

        boolean removeAll = false;

        boolean isAdded = true;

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

            if (!isAdded) {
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

            if (removeAll) {
                TestLog.debug("Removed all blocked channel");

                TestLog.debug("commit");
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);

            } else {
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

        return retValue;
    }

    public void execute() {

        boolean addService = false;

        TestLog.debug("Entering TestCase5: execute ");

        try {
            TestLog.debug("serviceSelector = new ServiceSelector()");
            serviceSelector = new ServiceSelector();

            TestLog.debug("Setting DVBService type DIGITAL_TV_MASK");
            serviceList = (DVBServiceList) serviceSelector
                    .createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

            TestLog.debug("Service list size : " + serviceList.size());
            if (serviceList.size() > 0) {
                service = (DVBService) serviceList.elementAt(0);
            }

            else {
                TestLog.debug("Service lit is empty. Testcase failed");
                setResult(FAIL);
            }

            if (service != null) {
                addService = epgServiceList.add(service);
            }

            else {
                TestLog.debug("NULL service. Testcase failed");
                setResult(FAIL);
            }

            if (addService) {
                persistentStoreManager
                        .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                TestLog.debug("Service added to blocked list");

                TestLog.debug("tuneToChannel" + " : Channel No. "
                        + service.getServiceChannelNumber());

                serviceSelector
                        .tuneToChannel(service.getServiceChannelNumber());

                channelNumber = serviceSelector.getCurrentChannelNumber();

                password[0] = (byte) (48 + ParameterExtractor.getIntParamValue(
                        tcp, "password[0]"));
                password[1] = (byte) (48 + ParameterExtractor.getIntParamValue(
                        tcp, "password[1]"));
                password[2] = (byte) (48 + ParameterExtractor.getIntParamValue(
                        tcp, "password[2]"));
                password[3] = (byte) (48 + ParameterExtractor.getIntParamValue(
                        tcp, "password[3]"));

                passwordVerify = VideoGuardManager.getInstance()
                        .verifyPassword(password);

                TestLog.debug("passwordVerify = " + passwordVerify);

                if (passwordVerify) {
                    overrideRestriction = VideoGuardManager.getInstance()
                            .overrideUserRestrictions(
                                    UserRestrictions.BLOCKED_SERVICE_MASK);

                    TestLog.debug("overrideRestriction = "
                            + overrideRestriction);

                    if (overrideRestriction) {

                        try {
                            TestLog.debug("OPERATING_MODE : "
                                    + SystemManager.getInstance()
                                            .getSTBOperatingMode());

                            if (SystemManager.getInstance()
                                    .getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                                TestLog.debug("1. OPERATING_MODE : "
                                        + SystemManager.getInstance()
                                                .getSTBOperatingMode());

                                Stream currentStream = StreamManager
                                        .getInstance().getStream();
                                currentStream.stop();

                                SystemManager
                                        .getInstance()
                                        .setSTBOperatingMode(
                                                SystemManager.OPERATING_MODE_STANDBY);
                                if (SystemManager.getInstance()
                                        .getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
                                    TestLog.debug("2. OPERATING_MODE : "
                                            + SystemManager.getInstance()
                                                    .getSTBOperatingMode());

                                    SystemManager
                                            .getInstance()
                                            .setSTBOperatingMode(
                                                    SystemManager.OPERATING_MODE_NORMAL);

                                    if (SystemManager.getInstance()
                                            .getSTBOperatingMode() == SystemManager.OPERATING_MODE_NORMAL) {
                                        TestLog.debug("3. OPERATING_MODE : "
                                                + SystemManager.getInstance()
                                                        .getSTBOperatingMode());
                                        TestLog
                                                .debug("registering VideogaurdManager Listner:");
                                        VideoGuardManager
                                                .getInstance()
                                                .registerCAStatusListener(
                                                        caListener = new CAStatusBlockedListener());
                                        serviceSelector
                                                .tuneToChannel(channelNumber);
                                        stall(20000);
                                    } else {
                                        TestLog
                                                .debug("Failed to set operating mode to normal");
                                        setResult(FAIL);
                                    }
                                } else {
                                    TestLog
                                            .debug("Operating mode is not standBy");
                                    setResult(FAIL);
                                }
                            } else {

                                TestLog.debug("Operating mode is not normal");
                                setResult(FAIL);
                            }

                        } catch (Exception e) {

                            TestLog.debug("ERR: General Exception: "
                                    + e.getMessage());
                            setResult(FAIL);
                        }

                    } else {
                        TestLog.debug("pin override is not happening");
                    }

                } else {
                    TestLog.debug("Invalid Password : Testcase failed");
                    setResult(FAIL);
                }

            }

            else {
                TestLog.debug("Service not added to blocked list");
                setResult(FAIL);
            }

        } catch (InvalidParameterException e) {
            TestLog.debug("Invalid parameter exception in execute");
            setResult(FAIL);
        } catch (ServiceNotFoundException e) {
            TestLog.debug("ServiceNotFoundException in execute");
            setResult(FAIL);
        } catch (InvalidLocatorException e) {
            TestLog.debug("InvalidLocatorException in execute");
            setResult(FAIL);
        } catch (InvalidServiceFilterException e) {
            TestLog.debug("InvalidServiceFilterException in execute");
            setResult(FAIL);
        } catch (StreamException e) {
            TestLog.debug("StreamException in execute");
            setResult(FAIL);
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException in execute");
            setResult(FAIL);
        } catch (IllegalArgumentException e) {
            TestLog.debug("IllegalArgumentException in execute");
            setResult(FAIL);
        } catch (Exception e) {
            TestLog.debug("ERR: General Exception: " + e.getMessage());
            setResult(FAIL);
        }
    }

    public class CAStatusBlockedListener implements CAStatusListener {

        public void caStatusChange(CAStatus caStatus, int purchaseStatus,
                Locator eventLocator, int notificationType) {

            TestLog.debug("Got caStatusChange Callback" + notificationType);

            TestLog.debug("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());

            CAMessage caMsg = caStatus.getCAMessage();

            TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

            if (caMsg.getNumber() == CAMessage.CHANNEL_BLOCKED) {

                if (channelNumber == serviceSelector.getCurrentChannelNumber()) {
                    TestLog.debug("TestCase passed");
                    setResult(PASS);
                    stall(0);
                } else {

                    TestLog.debug("Got CAMessage as : " + caMsg.getNumber());
                    TestLog.debug("TestCase failed");
                    setResult(FAIL);

                }
            }
        }

    }

    public void unInit() {

        boolean removeAll = false;

        TestLog.debug("Entering TestCase5: unInit");

        try {

            if (epgServiceList != null) {
                removeAll = epgServiceList.removeAll();

                if (removeAll) {
                    TestLog.debug("Removed all blocked channel");
                    persistentStoreManager
                            .commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                } else {
                    TestLog.debug("Couldnt remove all blocked channels");
                }

            }
        } catch (PersistentStoreException e) {
            TestLog.debug("PersistentStoreException in uninit");
        } catch (InvalidParameterException e) {
            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());

        }

        if (epgServiceList != null) {
            TestLog.debug("Destroying EPG service list");
            epgServiceList.destroy();
        }

        if (caListener != null) {
            try {
                TestLog.debug("Deregistering CAstautusListener");
                VideoGuardManager.getInstance().deRegisterCAStatusListener(
                        caListener);

            } catch (InvalidParameterException e) {
                TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());

            }
            caListener = null;
        }

        try {
            if (systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY) {
                systemManager
                        .setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
            }
        } catch (PersistentStoreException e) {
            TestLog.debug("Err: PersistentStoreException" + e.getMessage());
        } catch (InvalidParameterException e) {
            TestLog.debug("Err: InvalidParameterException" + e.getMessage()
                    + e.getMessageId());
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

        systemManager = null;

        TestLog.debug("End TestCase5");

    }
}
