/* ***************************************************************************
 *  Copyright (c) 2025  : Synamedia Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Evo Platform L3
 *  Task/Module Name    :  Service Information
 *  File Name           :  S19_T2_ServiceInformationRollbackOperations.java
 *  Author              :  Basavant
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ServiceInformation;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

/**
 * Test to Block a service and rollback. Steps:- Retrieve general service and
 * select one service from it. Retrieve blocked modifiable service list and add
 * one service to it. rollback the changes.Now again retrieve the blocked read
 * only list. If size of blocked servicelist is same and no any exception
 * occurred pass the test case else fail the test case. In Cleanup part delete(if
 * added) the added service
 */

public class S19_T2_ServiceInformationRollbackOperations extends TestCase {

    private String testcaseName = "S19_T2_ServiceInformationRollbackOperations ";
    private boolean exceptioncaught = false;
    private int initialBlockedSerSize = 0;
    private int newBlockedSerSize = 0;
    private ServiceListFactory serviceListFactory;
    private EPGServiceList generalList = null;
    private EPGServiceList epgServiceList;
    private EPGServiceList epgServiceList1;
    private EPGServiceList epgServiceList2;
    private Service serviceToAdd;
    public String serviceName;
    private boolean serviceAdded;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug(testcaseName + "init start");
        serviceListFactory = ServiceListFactory.getInstance();
        getGeneralServiceList();
        getBlockedModifiableList();
        addServiceToBlock();
        TestLog.debug(testcaseName + "init ends");
        return true;
    }

    public void execute() {
        TestLog.debug(testcaseName + "execute start");
        getBlockedList();
        validateResult();
        TestLog.debug(testcaseName + "execute ends");
    }

    private void getBlockedList() {
        TestLog.debug(testcaseName + "getBlockedList start");

        EPGServiceListFilter[] serviceFilter1 = new EPGServiceListFilter[2];
        serviceFilter1[0] = (EPGServiceListFilter) EPGServiceListFilter
                .getEPGServiceListFilter();
        TestLog.debug(testcaseName + ", serviceFilter is got");

        CompositeServiceFilter compositeServiceFilter1 = CompositeServiceFilter
                .getCompositeServiceFilter();
        try {
            serviceFilter1[0]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
            serviceFilter1[0].setBlock(EnhancedServiceFilter.BLOCK);
            serviceFilter1[0].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            serviceFilter1[0]
                    .setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
            compositeServiceFilter1.add(serviceFilter1[0]);

            serviceFilter1[1] = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();
            serviceFilter1[1]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);

            serviceFilter1[1].setBlock(EnhancedServiceFilter.BLOCK);
            serviceFilter1[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            serviceFilter1[1]
                    .setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
            compositeServiceFilter1.add(serviceFilter1[1]);
            TestLog.debug(testcaseName + " composite service filter is added");

            epgServiceList1 = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter1);
            TestLog.debug(testcaseName + ",  EpgServiceList size = "
                    + epgServiceList1.size());

            for (int index = 0; index < epgServiceList1.size(); index++) {
                Service service = (Service) epgServiceList1.get(index);
                TestLog.debug(testcaseName + " service at index [" + index
                        + "] = " + service.getServiceName());
                if (serviceName.equals(service.getServiceName())) {
                    serviceAdded = true;
                }
            }
            newBlockedSerSize = epgServiceList1.size();
            TestLog.debug(testcaseName + " newBlockedSerSize = "
                    + newBlockedSerSize);

        } catch (InvalidParameterException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidParameterException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        } catch (ObjectNotCreatedException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "ObjectNotCreatedException ocured !! id= "
                    + e.getExceptionID());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidServiceException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        }

        TestLog.debug(testcaseName + "getBlockedList ends");

    }

    private void getBlockedModifiableList() {
        TestLog.debug(testcaseName + "getBlockedModifiableList starts");
        CompositeServiceFilter compositeFilter = CompositeServiceFilter
                .getCompositeServiceFilter();
        EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];

        try {
            serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();
            serviceFilter[0]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
            serviceFilter[0].setBlock(EnhancedServiceFilter.BLOCK);
            serviceFilter[0].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            serviceFilter[0]
                    .setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

            compositeFilter.add(serviceFilter[0]);

            serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();
            serviceFilter[1]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
            serviceFilter[1].setBlock(EnhancedServiceFilter.BLOCK);
            serviceFilter[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            serviceFilter[1]
                    .setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

            compositeFilter.add(serviceFilter[1]);

            epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeFilter);

            TestLog.debug(testcaseName + ",  EpgServiceList size = "
                    + epgServiceList.size());
            Service service = null;
            for (int index = 0; index < epgServiceList.numberOfValidServices(); index++) {
                service = (Service) epgServiceList.get(index);
                TestLog.debug(testcaseName + " service at index [" + index
                        + "] = " + service.getServiceName());
            }

        } catch (InvalidParameterException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidParameter Exception ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        } catch (ObjectNotCreatedException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "ObjectNotCreatedException ocured !! id= "
                    + e.getExceptionID());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidServiceException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        } catch (Exception e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName + "Exception ocured !! id= "
                    + e.getMessage());
            e.printStackTrace();
        }
        TestLog.debug(testcaseName + "getBlockedModifiableList ends");

    }

    private void validateResult() {
        TestLog.debug(testcaseName + "validateResult start");
        TestLog.debug(testcaseName + " initialBlockedSerSize = "
                + initialBlockedSerSize);
        TestLog.debug(testcaseName + " newBlockedSerSize = "
                + newBlockedSerSize);
        TestLog.debug(testcaseName + " serviceAdded = " + serviceAdded);

        TestLog.debug(testcaseName + " exceptioncaught = " + exceptioncaught);
        /*
         * newBlockedSerSize should be greater than 1 by initialBlockedSerSize
         * and exceptioncaught should false
         */
        if ((newBlockedSerSize == initialBlockedSerSize)
                && (exceptioncaught == false) && (serviceAdded == false)) {
            TestLog.debug(testcaseName + " Test PASSED");
            setResult(PASS);
        } else {
            TestLog.debug(testcaseName + " Test FAILED");
            setResult(FAIL);
        }
        TestLog.debug(testcaseName + "validateResult ends");

    }

    public void unInit() {
        TestLog.debug(testcaseName + " uninit starts");
        cleanup();

        TestLog.debug(testcaseName + " uninit ends");
    }

    private void cleanup() {
        TestLog.debug(testcaseName + " cleanup starts");
        if (epgServiceList != null) {
            epgServiceList.destroy();
            epgServiceList = null;
        }
        getBlockedModifiedList();
        removeAllBlockedService();
        serviceListFactory = null;
        TestLog.debug(testcaseName + " cleanup ends");
    }

    private void removeAllBlockedService() {
        TestLog.debug(testcaseName + "removeAllBlockedService starts");
        try {
            if (epgServiceList2.size() > 0) {
                epgServiceList2.removeAll();
                TestLog.debug(testcaseName + " service is removed ");
                PersistentStoreManager persist = PersistentStoreManager
                        .getInstance();
                TestLog.debug(testcaseName + " PersistentStoreManager is got");
                persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                TestLog.debug(testcaseName
                        + " removeAllBlockedService is commited");
            }
        } catch (PersistentStoreException e) {
            TestLog.debug(testcaseName
                    + "PersistentStoreException ocured !! id= "
                    + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug(testcaseName
                    + "InvalidParameterException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        }

        if (epgServiceList2 != null) {
            epgServiceList2.destroy();
            epgServiceList2 = null;
        }
        TestLog.debug(testcaseName + "removeAllBlockedService ends");
    }

    private void getBlockedModifiedList() {
        TestLog.debug(testcaseName + "getBlockedModifiedList starts");
        CompositeServiceFilter compositeFilter = CompositeServiceFilter
                .getCompositeServiceFilter();
        EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];

        try {
            serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();
            serviceFilter[0]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
            serviceFilter[0].setBlock(EnhancedServiceFilter.BLOCK);
            serviceFilter[0].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            serviceFilter[0]
                    .setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

            compositeFilter.add(serviceFilter[0]);

            serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();
            serviceFilter[1]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
            serviceFilter[1].setBlock(EnhancedServiceFilter.BLOCK);
            serviceFilter[1].setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            serviceFilter[1]
                    .setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);

            compositeFilter.add(serviceFilter[1]);

            epgServiceList2 = serviceListFactory
                    .getEPGServiceList(compositeFilter);

            TestLog.debug(testcaseName + ",  EpgServiceList size = "
                    + epgServiceList2.size() + " valid size = "
                    + epgServiceList2.numberOfValidServices());
            Service service = null;
            for (int index = 0; index < epgServiceList2.size(); index++) {
                service = (Service) epgServiceList2.get(index);
                TestLog.debug(testcaseName + " service at index [" + index
                        + "] = " + service.getServiceName());
            }
        } catch (InvalidParameterException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidParameter Exception ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        } catch (ObjectNotCreatedException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "ObjectNotCreatedException ocured !! id= "
                    + e.getExceptionID());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidServiceException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        } catch (Exception e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName + "Exception ocured !! id= "
                    + e.getMessage());
            e.printStackTrace();
        }
        TestLog.debug(testcaseName + "getBlockedModifiedList ends");

    }

    private void getGeneralServiceList() {
        TestLog.debug(testcaseName + "getGeneralServiceList starts");
        CompositeServiceFilter compositeFilter = CompositeServiceFilter
                .getCompositeServiceFilter();
        EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];

        serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter
                .getEPGServiceListFilter();

        try {
            serviceFilter[0]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
            serviceFilter[0]
                    .setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
            serviceFilter[0]
                    .setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
            serviceFilter[0].setEPGInfoBits((byte) 0);

            compositeFilter.add(serviceFilter[0]);

            serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter
                    .getEPGServiceListFilter();
            serviceFilter[1]
                    .setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
            serviceFilter[1]
                    .setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
            serviceFilter[1]
                    .setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
            serviceFilter[1].setEPGInfoBits((byte) 0);

            compositeFilter.add(serviceFilter[1]);

            generalList = serviceListFactory.getEPGServiceList(compositeFilter);

            TestLog.debug(testcaseName + " generalList size = "
                    + generalList.size());

            Service service = null;
            for (int index = 0; index < generalList.size(); index++) {
                service = (Service) generalList.get(index);
                TestLog.debug(testcaseName + " service at index [" + index
                        + "] = " + service.getServiceName());
            }
        } catch (InvalidParameterException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidParameterException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        } catch (ObjectNotCreatedException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "ObjectNotCreatedException ocured !! id= "
                    + e.getExceptionID());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName
                    + "InvalidServiceException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        }
        TestLog.debug(testcaseName + "getGeneralServiceList ends");
    }

    private void addServiceToBlock() {
        TestLog.debug(testcaseName + "addServiceToBlock start");
        try {
            serviceToAdd = null;
            for (int i = 0; i < generalList.size(); i++) {
                serviceToAdd = (Service) generalList.get(i);
                if (serviceToAdd.isBlockedService() == false) {
                    TestLog.debug(testcaseName + " service added = "
                            + serviceToAdd.getServiceName());
                    serviceName = serviceToAdd.getServiceName();
                    TestLog.debug(testcaseName + " serviceName= " + serviceName);
                    break;
                } else {
                    TestLog.debug(testcaseName + " service already blocked = "
                            + serviceToAdd.getServiceName());
                }
            }
            if (generalList != null) {
                generalList.destroy();
                generalList = null;
            }
            initialBlockedSerSize = epgServiceList.size();
            epgServiceList.add(serviceToAdd);
            PersistentStoreManager persist = PersistentStoreManager
                    .getInstance();
            TestLog.debug(testcaseName + "PersistentStoreManager is got");
            persist.rollback(EPGServiceList.LIST_CATEGORY_BLOCK);
            TestLog.debug(testcaseName + "commit is successful");
            if (epgServiceList != null) {
                epgServiceList.destroy();
                epgServiceList = null;
            }

        } catch (PersistentStoreException e) {
            TestLog.debug(testcaseName
                    + "PersistentStoreException ocured !! id= "
                    + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug(testcaseName
                    + "InvalidParameterException ocured !! id= "
                    + e.getMessage());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            TestLog.debug(testcaseName
                    + "InvalidServiceException ocured !! id= "
                    + e.getMessageId());
            e.printStackTrace();
        }
        TestLog.debug(testcaseName + "addServiceToBlock ends");
    }

}
