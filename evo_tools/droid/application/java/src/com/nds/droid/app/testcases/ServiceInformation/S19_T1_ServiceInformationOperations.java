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
 *  File Name           :  S19_T1_ServiceInformationOperations.java
 *  Author              :  Ajayk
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
 * Service Information operations test performing two phases:
 *  - Phase 1: Ensure the blocked services list is empty (retrieve modifiable list, remove all, then validate read-only list size is 0).
 *  - Phase 2: Select a non-blocked service, add it to the blocked modifiable list, commit to persistent store, then validate read-only list increased by 1.
 * Includes cleanup to remove blocked services added during execution.
 */
public class S19_T1_ServiceInformationOperations extends TestCase {
    // --- Phase 1: Verify blocked list empty (retrieve, clear, validate) ---
    private String testcaseName_EmptyBlocked = "S19_T1_EmptyBlocked_ServiceInformationOperations";
    // Shared exception flag used across both phases
    private boolean exceptioncaught = false;
    private ServiceListFactory serviceListFactory_EmptyBlocked;
    private EPGServiceList epgServiceList_EmptyBlocked;
    private EPGServiceList epgServiceList1_EmptyBlocked;

    // --- Phase 2: Add a service to block and commit; then validate ---
    private String testcaseName_AddBlock = "S19_T1_AddBlock_ServiceInformationOperations";
    private int initialBlockedSerSize_AddBlock = 0;
    private int newBlockedSerSize_AddBlock = 0;
    private ServiceListFactory serviceListFactory_AddBlock;
    private EPGServiceList generalList_AddBlock = null;
    private EPGServiceList epgServiceList_AddBlock;
    private EPGServiceList epgServiceList1_AddBlock;
    private EPGServiceList epgServiceList2_AddBlock;

    // Validation flags to aggregate results at the end of execute()
    private boolean validationEmptyBlockedPassed = false;
    private boolean validationAddBlockPassed = false;

    // --- Test framework entry points ---
    public boolean init(String sequenceId, TestCaseParam param) {
        // Phase 1 init: prepare modifiable blocked list and clear existing entries
        TestLog.debug(testcaseName_EmptyBlocked + "init start");
        serviceListFactory_EmptyBlocked = ServiceListFactory.getInstance();
        getBlockedModifiableList_EmptyBlocked();
        removeAllBlockedService_EmptyBlocked();
        TestLog.debug(testcaseName_EmptyBlocked + "init ends");
        stall(5000);
        return true;
    }

    public void execute() {
        // Phase 1 execute: retrieve read-only blocked list and validate it's empty
        TestLog.debug(testcaseName_EmptyBlocked + " execute start");
        getBlockedList_EmptyBlocked();
        validateResult_EmptyBlocked();
        exceptioncaught = false;
        TestLog.debug(testcaseName_EmptyBlocked + " execute ends");

        // Phase 2 init: gather general list, get modifiable blocked list, add one service, and commit
        TestLog.debug(testcaseName_AddBlock + "init start");
        serviceListFactory_AddBlock = ServiceListFactory.getInstance();
        getGeneralServiceList();
        getBlockedModifiableList_AddBlock();
        addServiceToBlock_AddBlock();
        TestLog.debug(testcaseName_AddBlock + "init ends");

        // Phase 2 execute: retrieve read-only blocked list and validate size increased by 1
        TestLog.debug(testcaseName_AddBlock + "execute start");
        getBlockedList_AddBlock();
        validateResult_AddBlock();
        // Set the final test result based on both validations
        if (validationEmptyBlockedPassed && validationAddBlockPassed) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
        TestLog.debug(testcaseName_AddBlock + "execute ends");
    }

    public void unInit() {
        // Phase 1 cleanup
        TestLog.debug(testcaseName_EmptyBlocked + "uninit starts");
        cleanup_EmptyBlocked();
        TestLog.debug(testcaseName_EmptyBlocked + "uninit ends");

        // Phase 2 cleanup: remove blocked services and release resources
        TestLog.debug(testcaseName_AddBlock + " uninit starts");
        cleanup_AddBlock();
        TestLog.debug(testcaseName_AddBlock + " uninit ends");
    }

    private void validateResult_EmptyBlocked() {
        TestLog.debug(testcaseName_EmptyBlocked + " validateResult starts");
        TestLog.debug(testcaseName_EmptyBlocked + " epgServiceList1.size() = "
                + epgServiceList1_EmptyBlocked.size());
	TestLog.debug(testcaseName_EmptyBlocked + " exceptioncaught = " + exceptioncaught);
	TestLog.debug(testcaseName_EmptyBlocked + " validation ends");
	if ((epgServiceList1_EmptyBlocked.size() == 0) && (exceptioncaught == false)) {
            TestLog.debug(testcaseName_EmptyBlocked + " Test Passed");
            validationEmptyBlockedPassed = true;
        } else {
            TestLog.debug(testcaseName_EmptyBlocked + " Test Failed");
            validationEmptyBlockedPassed = false;
        }
    }

    private void getBlockedList_EmptyBlocked() {
        TestLog.debug(testcaseName_EmptyBlocked + "getBlockedList start");
        serviceListFactory_EmptyBlocked = ServiceListFactory.getInstance();
        CompositeServiceFilter comp = buildBlockedCompositeFilter(testcaseName_EmptyBlocked);
        epgServiceList1_EmptyBlocked = getServiceList(serviceListFactory_EmptyBlocked, comp, testcaseName_EmptyBlocked);
        if (epgServiceList1_EmptyBlocked != null) {
            logServiceList(testcaseName_EmptyBlocked, epgServiceList1_EmptyBlocked);
        }
        TestLog.debug(testcaseName_EmptyBlocked + "getBlockedList ends");
    }

    private void getBlockedModifiableList_EmptyBlocked() {
    	epgServiceList_EmptyBlocked = getBlockedModifiableListCommon(serviceListFactory_EmptyBlocked, testcaseName_EmptyBlocked);
    }

    private void cleanup_EmptyBlocked() {
        TestLog.debug(testcaseName_EmptyBlocked + "cleanup start");
        if (epgServiceList1_EmptyBlocked != null) {
            epgServiceList1_EmptyBlocked.destroy();
            epgServiceList1_EmptyBlocked = null;
        }
        serviceListFactory_EmptyBlocked = null;
        TestLog.debug(testcaseName_EmptyBlocked + "cleanup ends");
    }

    private void removeAllBlockedService_EmptyBlocked() {
        TestLog.debug(testcaseName_EmptyBlocked + "removeAllBlockedService starts");
        removeAllBlockedServiceCommon(epgServiceList_EmptyBlocked, testcaseName_EmptyBlocked);
        if (epgServiceList_EmptyBlocked != null) {
            epgServiceList_EmptyBlocked.destroy();
            epgServiceList_EmptyBlocked = null;
        }
        TestLog.debug(testcaseName_EmptyBlocked + "removeAllBlockedService ends");
    }

    // --- SerInfo_011_AddBlockAndCommit methods ---
    private void getBlockedList_AddBlock() {
        TestLog.debug(testcaseName_AddBlock + "getBlockedList start");
        CompositeServiceFilter comp = buildBlockedCompositeFilter(testcaseName_AddBlock);
        epgServiceList1_AddBlock = getServiceList(serviceListFactory_AddBlock, comp, testcaseName_AddBlock);
        if (epgServiceList1_AddBlock != null) {
            logServiceList(testcaseName_AddBlock, epgServiceList1_AddBlock);
            newBlockedSerSize_AddBlock = epgServiceList1_AddBlock.size();
            TestLog.debug(testcaseName_AddBlock + " newBlockedSerSize = " + newBlockedSerSize_AddBlock);
        }
        TestLog.debug(testcaseName_AddBlock + "getBlockedList ends");
    }

    private void getBlockedModifiableList_AddBlock() {
	TestLog.debug(testcaseName_AddBlock + "getBlockedModifiableList starts");
	epgServiceList_AddBlock = getBlockedModifiableListCommon(serviceListFactory_AddBlock, testcaseName_AddBlock);
	TestLog.debug(testcaseName_AddBlock + "getBlockedModifiableList ends");
    }

    private void validateResult_AddBlock() {
        TestLog.debug(testcaseName_AddBlock + "validateResult start");
        TestLog.debug(testcaseName_AddBlock + " initialBlockedSerSize = " + initialBlockedSerSize_AddBlock);
        TestLog.debug(testcaseName_AddBlock + " newBlockedSerSize = " + newBlockedSerSize_AddBlock);
	TestLog.debug(testcaseName_AddBlock + " exceptioncaught = " + exceptioncaught);
	if (((newBlockedSerSize_AddBlock - initialBlockedSerSize_AddBlock) == 1) && (exceptioncaught == false)) {
            TestLog.debug(testcaseName_AddBlock + " Test PASSED");
            validationAddBlockPassed = true;
        } else {
            TestLog.debug(testcaseName_AddBlock + " Test FAILED");
            validationAddBlockPassed = false;
        }
        TestLog.debug(testcaseName_AddBlock + "validateResult ends");
    }

    private void cleanup_AddBlock() {
        TestLog.debug(testcaseName_AddBlock + " cleanup starts");
        if (epgServiceList_AddBlock != null) {
            epgServiceList_AddBlock.destroy();
            epgServiceList_AddBlock = null;
        }
        getBlockedModifiedList_AddBlock();
        removeAllBlockedService_AddBlock();
        serviceListFactory_AddBlock = null;
        TestLog.debug(testcaseName_AddBlock + " cleanup ends");
    }

    private void removeAllBlockedService_AddBlock() {
        TestLog.debug(testcaseName_AddBlock + "removeAllBlockedService starts");
        removeAllBlockedServiceCommon(epgServiceList2_AddBlock, testcaseName_AddBlock);
        if (epgServiceList2_AddBlock != null) {
            epgServiceList2_AddBlock.destroy();
            epgServiceList2_AddBlock = null;
        }
        TestLog.debug(testcaseName_AddBlock + "removeAllBlockedService ends");
    }

    private void getBlockedModifiedList_AddBlock() {
    epgServiceList2_AddBlock = getBlockedModifiableListCommon(serviceListFactory_AddBlock, testcaseName_AddBlock);
    }

    // Common builder for blocked modifiable lists used in both phases
    private EPGServiceList getBlockedModifiableListCommon(ServiceListFactory factory, String testcaseName) {
        TestLog.debug(testcaseName + "getBlockedModifiableList starts");
        CompositeServiceFilter compositeFilter = buildBlockedCompositeFilter(testcaseName);
        EPGServiceList list = getServiceList(factory, compositeFilter, testcaseName);
        if (list != null) {
            TestLog.debug(testcaseName + ",  EpgServiceList size = " + list.numberOfValidServices() + " valid size = " + list.numberOfValidServices());
            logServiceList(testcaseName, list);
        }
        TestLog.debug(testcaseName + "getBlockedModifiableList ends");
        return list;
    }

    // Build the composite filter for blocked services across both networks
    private CompositeServiceFilter buildBlockedCompositeFilter(String testcaseName) {
        CompositeServiceFilter compositeFilter = CompositeServiceFilter.getCompositeServiceFilter();
        try {
            EPGServiceListFilter f0 = (EPGServiceListFilter) EPGServiceListFilter.getEPGServiceListFilter();
            f0.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
            f0.setBlock(EnhancedServiceFilter.BLOCK);
            f0.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            f0.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
            compositeFilter.add(f0);

            EPGServiceListFilter f1 = (EPGServiceListFilter) EPGServiceListFilter.getEPGServiceListFilter();
            f1.setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
            f1.setBlock(EnhancedServiceFilter.BLOCK);
            f1.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);
            f1.setListSubType(EPGServiceListFilter.LIST_SUB_TYPE_ALL);
            compositeFilter.add(f1);

            TestLog.debug(testcaseName + " composite service filter is added");
        } catch (InvalidParameterException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName + "InvalidParameterException occurred !! id= " + e.getMessageId());
            e.printStackTrace();
        }
        return compositeFilter;
    }

    // Retrieve list with exception handling
    private EPGServiceList getServiceList(ServiceListFactory factory, CompositeServiceFilter compositeFilter, String testcaseName) {
        try {
            return factory.getEPGServiceList(compositeFilter);
        } catch (ObjectNotCreatedException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName + "ObjectNotCreatedException occurred !! id= " + e.getExceptionID());
            e.printStackTrace();
        }
        return null;
    }

    // Uniform service list logging
    private void logServiceList(String testcaseName, EPGServiceList list) {
        Service service = null;
        for (int index = 0; index < list.numberOfValidServices(); index++) {
            service = (Service) list.get(index);
            try {
				TestLog.debug(testcaseName + " service at index [" + index + "] = " + service.getServiceName());
			} catch (InvalidServiceException e) {
				e.printStackTrace();
			}
        }
    }

    // Common remove-all + commit for blocked lists
    private void removeAllBlockedServiceCommon(EPGServiceList list, String testcaseName) {
        try {
            if (list != null && list.size() > 0) {
                list.removeAll();
                TestLog.debug(testcaseName + " service is removed ");
                PersistentStoreManager persist = PersistentStoreManager.getInstance();
                TestLog.debug(testcaseName + " PersistentStoreManager retrieved");
                persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
                TestLog.debug(testcaseName + " removeAllBlockedService is commited");
            }
        } catch (PersistentStoreException e) {
            TestLog.debug(testcaseName + "PersistentStoreException occurred !! id= " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug(testcaseName + "InvalidParameterException occurred !! id= " + e.getMessageId());
            e.printStackTrace();
        }
    }

    private void getGeneralServiceList() {
        TestLog.debug(testcaseName_AddBlock + "getGeneralServiceList starts");
        CompositeServiceFilter compositeFilter = CompositeServiceFilter.getCompositeServiceFilter();
        EPGServiceListFilter[] serviceFilter = new EPGServiceListFilter[2];
        serviceFilter[0] = (EPGServiceListFilter) EPGServiceListFilter.getEPGServiceListFilter();
        try {
            serviceFilter[0].setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);
            serviceFilter[0].setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
            serviceFilter[0].setServiceFilterEndChannelNumber(ServiceInformationSuite.END_CHANNEL_NUMBER);
            serviceFilter[0].setEPGInfoBits((byte) 0);
            compositeFilter.add(serviceFilter[0]);
            serviceFilter[1] = (EPGServiceListFilter) EPGServiceListFilter.getEPGServiceListFilter();
            serviceFilter[1].setNetworkType(EnhancedServiceFilter.NETWORK_TYPE_OTHER_NETWORK);
            serviceFilter[1].setDVBServiceTypeMask(ServiceInformationSuite.DVB_SERVICE_MASK);
            serviceFilter[1].setOtherNetworkServiceListSource(EnhancedServiceFilter.OTHER_NETWORK_SERVICE_LIST_SOURCE_STORED);
            serviceFilter[1].setEPGInfoBits((byte) 0);
            compositeFilter.add(serviceFilter[1]);
            generalList_AddBlock = serviceListFactory_AddBlock.getEPGServiceList(compositeFilter);
            TestLog.debug(testcaseName_AddBlock + " generalList size = " + generalList_AddBlock.size());
            Service service = null;
            for (int index = 0; index < generalList_AddBlock.size(); index++) {
                service = (Service) generalList_AddBlock.get(index);
                TestLog.debug(testcaseName_AddBlock + " service at index [" + index + "] = " + service.getServiceName());
            }
        } catch (InvalidParameterException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName_AddBlock + "InvalidParameterException occurred !! id= " + e.getMessageId());
            e.printStackTrace();
        } catch (ObjectNotCreatedException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName_AddBlock + "ObjectNotCreatedException occurred !! id= " + e.getExceptionID());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName_AddBlock + "InvalidServiceException occurred !! id= " + e.getMessageId());
            e.printStackTrace();
        }
        TestLog.debug(testcaseName_AddBlock + "getGeneralServiceList ends");
    }

    private void addServiceToBlock_AddBlock() {
        TestLog.debug(testcaseName_AddBlock + "addServiceToBlock start");
        try {
            Service service = null;
            for (int i = 0; i < generalList_AddBlock.size(); i++) {
                service = (Service) generalList_AddBlock.get(i);
                if (service.isBlockedService() == false) {
                    TestLog.debug(testcaseName_AddBlock + " service added = " + service.getServiceName());
                    break;
                } else {
                    TestLog.debug(testcaseName_AddBlock + " service already blocked = " + service.getServiceName());
                }
            }
            if (generalList_AddBlock != null) {
                generalList_AddBlock.destroy();
                generalList_AddBlock = null;
            }
            initialBlockedSerSize_AddBlock = epgServiceList_AddBlock.size();
            epgServiceList_AddBlock.add(service);
            PersistentStoreManager persist = PersistentStoreManager.getInstance();
            TestLog.debug(testcaseName_AddBlock + "PersistentStoreManager retrieved");
            persist.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
            TestLog.debug(testcaseName_AddBlock + "commit is successful");
            if (epgServiceList_AddBlock != null) {
                epgServiceList_AddBlock.destroy();
                epgServiceList_AddBlock = null;
            }
        } catch (PersistentStoreException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName_AddBlock + "PersistentStoreException occurred !! id= " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName_AddBlock + "InvalidParameterException occurred !! id= " + e.getMessage());
            e.printStackTrace();
        } catch (InvalidServiceException e) {
            exceptioncaught = true;
            TestLog.debug(testcaseName_AddBlock + "InvalidServiceException occurred !! id= " + e.getMessageId());
            e.printStackTrace();
        }
        TestLog.debug(testcaseName_AddBlock + "addServiceToBlock ends");
    }
}
