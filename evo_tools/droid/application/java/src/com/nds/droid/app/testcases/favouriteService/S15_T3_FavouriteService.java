package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/**
 * S15_T3_FavouriteService: Merged L3 Favourite Service Test
 * Covers:
 *  - TestCase11: SetFavouriteService(service, slotNum) for non-super user, expect InvalidFilterException
 *  - TestCase12: Reorder favourite services for super user, expect success
 *  - TestCase13: Reorder favourite services for non-super user, expect success
 *  - TestCase14: SetFavouriteService(service) for non-super user with LIST_TYPE_FAVOURITE_UNIQUE, expect InvalidFilterException
 */
public class S15_T3_FavouriteService extends TestCase {

    private static final int RESULT_ERROR = 2;

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        TestLog.debug("S15_T3_FavouriteService: init()");
        try {
            status = remover.removeAllFavouriteServices();
        } catch (IllegalStateException e) {
            TestLog.debug("ERR: Exception in init: IllegalStateException");
            e.printStackTrace();
        } catch (NoSuchElementException e) {
            TestLog.debug("ERR: Exception in init: NoSuchElementException");
            e.printStackTrace();
        } catch (PersistentStoreException e) {
            TestLog.debug("ERR: Exception in init: PersistentStoreException");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("ERR: Exception in init: InvalidParameterException");
            e.printStackTrace();
        } catch (InvalidFilterException e) {
            TestLog.debug("ERR: Exception in init: InvalidFilterException");
            e.printStackTrace();
        }
        return status;
    }

    public void execute() {
        boolean allPassed = true;
        boolean errorOccurred = false;

        // --- Scenario 1: TestCase11 ---
        TestLog.debug("S15_T3: Scenario 1 - SetFavouriteService(service, slotNum) for non-super user");
        boolean scenario1Passed = false;
        try {
            ScenarioResult result = testCase11();
            scenario1Passed = result.passed;
            errorOccurred |= result.error;
        } catch (Exception e) {
            TestLog.debug("Scenario 1 Exception: " + e.getMessage());
        }
        allPassed &= scenario1Passed;

        // --- Scenario 2: TestCase12 ---
        TestLog.debug("S15_T3: Scenario 2 - Reorder favourite services for super user");
        boolean scenario2Passed = false;
        try {
            ScenarioResult result = testCase12();
            scenario2Passed = result.passed;
            errorOccurred |= result.error;
        } catch (Exception e) {
            TestLog.debug("Scenario 2 Exception: " + e.getMessage());
        }
        allPassed &= scenario2Passed;

        // --- Scenario 3: TestCase13 ---
        TestLog.debug("S15_T3: Scenario 3 - Reorder favourite services for non-super user");
        boolean scenario3Passed = false;
        try {
            ScenarioResult result = testCase13();
            scenario3Passed = result.passed;
            errorOccurred |= result.error;
        } catch (Exception e) {
            TestLog.debug("Scenario 3 Exception: " + e.getMessage());
        }
        allPassed &= scenario3Passed;

        // --- Scenario 4: TestCase14 ---
        TestLog.debug("S15_T3: Scenario 4 - SetFavouriteService(service) for non-super user with LIST_TYPE_FAVOURITE_UNIQUE");
        boolean scenario4Passed = false;
        try {
            ScenarioResult result = testCase14();
            scenario4Passed = result.passed;
            errorOccurred |= result.error;
        } catch (Exception e) {
            TestLog.debug("Scenario 4 Exception: " + e.getMessage());
        }
        allPassed &= scenario4Passed;

        if (errorOccurred) {
            setResult(RESULT_ERROR);
        } else {
            setResult(allPassed ? PASS : FAIL);
        }
    }

    // Helper class for scenario result
    private static class ScenarioResult {
        boolean passed;
        boolean error;
        ScenarioResult(boolean passed, boolean error) {
            this.passed = passed;
            this.error = error;
        }
    }

    // Scenario 1: TestCase11
    private ScenarioResult testCase11() {
        int userIndex = 0;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        UserManager userManager = UserManager.getInstance();
        User user = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        ServiceSelector serviceSelector = new ServiceSelector();
        DVBService service1 = null, service2 = null;
        DVBServiceList serviceList = null;
        int slotNum = 0;
        boolean status = false;
        boolean error = false;

        try {
            serviceList = (DVBServiceList) serviceSelector.createServiceList(serviceMask);
            if (serviceList.size() > 1) {
                service1 = (DVBService) serviceList.elementAt(0);
                service2 = (DVBService) serviceList.elementAt(1);
            }
            favServiceFilter.setFilterType(favouriteListType);
            list = userManager.getUserList();
            user = (User) list.elementAt(userIndex);

            if (user != null && service1 != null && service2 != null) {
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service1);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                try {
                    favServiceList.SetFavouriteService(service2, slotNum);
                    user.setFavouriteServiceList(favServiceList);
                    user.commit();
                } catch (InvalidFilterException e) {
                    TestLog.info("Scenario 1: InvalidFilterException occurred: PASS");
                    status = true;
                }
            } else {
                TestLog.debug("Scenario 1: Insufficient services: testcase ERROR");
                error = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 1: Exception: " + e.getMessage());
        }
        return new ScenarioResult(status, error);
    }

    // Scenario 2: TestCase12
    private ScenarioResult testCase12() {
        int listSize = -1;
        int slotNum = 1;
        int slot_0_channel = 0, slot_1_channel = 0, slot_2_channel = 0;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        UserManager userManager = UserManager.getInstance();
        SuperUser user = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        ServiceSelector serviceSelector = new ServiceSelector();
        DVBService service1 = null, service2 = null, service3 = null, service = null;
        DVBServiceList serviceList = null;
        boolean status = false;
        boolean error = false;

        try {
            serviceList = (DVBServiceList) serviceSelector.createServiceList(serviceMask);
            if (serviceList.size() > 2) {
                service1 = (DVBService) serviceList.elementAt(0);
                service2 = (DVBService) serviceList.elementAt(1);
                service3 = (DVBService) serviceList.elementAt(2);
            }
            favServiceFilter.setFilterType(favouriteListType);
            user = userManager.getSuperUser();
            if (user != null && service1 != null && service2 != null && service3 != null) {
                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service1);
                favServiceList.SetFavouriteService(service2);
                favServiceList.SetFavouriteService(service3);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                service = (DVBService) favServiceList.elementAt(0);
                slot_0_channel = service.getServiceChannelNumber();
                service = (DVBService) favServiceList.elementAt(1);
                slot_1_channel = service.getServiceChannelNumber();
                service = (DVBService) favServiceList.elementAt(2);
                slot_2_channel = service.getServiceChannelNumber();
                listSize = favServiceList.size();

                favServiceList.SetFavouriteService(service1, slotNum);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                if (favServiceList.size() == listSize) {
                    service = (DVBService) favServiceList.elementAt(0);
                    if (slot_1_channel == service.getServiceChannelNumber()) {
                        service = (DVBService) favServiceList.elementAt(1);
                        if (slot_0_channel == service.getServiceChannelNumber()) {
                            service = (DVBService) favServiceList.elementAt(2);
                            if (slot_2_channel == service.getServiceChannelNumber()) {
                                status = true;
                            }
                        }
                    }
                }
            } else {
                TestLog.debug("Scenario 2: Insufficient services: testcase ERROR");
                error = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 2: Exception: " + e.getMessage());
        }
        return new ScenarioResult(status, error);
    }

    // Scenario 3: TestCase13
    private ScenarioResult testCase13() {
        int listSize = -1;
        int slotNum = 1;
        int slot_0_channel = 0, slot_1_channel = 0, slot_2_channel = 0;
        int userIndex = 0;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        UserManager userManager = UserManager.getInstance();
        User user = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        ServiceSelector serviceSelector = new ServiceSelector();
        DVBService service1 = null, service2 = null, service3 = null, service = null;
        DVBServiceList serviceList = null;
        boolean status = false;
        boolean error = false;

        try {
            serviceList = (DVBServiceList) serviceSelector.createServiceList(serviceMask);
            if (serviceList.size() > 2) {
                service1 = (DVBService) serviceList.elementAt(0);
                service2 = (DVBService) serviceList.elementAt(1);
                service3 = (DVBService) serviceList.elementAt(2);
            }
            favServiceFilter.setFilterType(favouriteListType);
            list = userManager.getUserList();
            user = (User) list.elementAt(userIndex);
            if (user != null && service1 != null && service2 != null && service3 != null) {
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service1);
                favServiceList.SetFavouriteService(service2);
                favServiceList.SetFavouriteService(service3);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                service = (DVBService) favServiceList.elementAt(0);
                slot_0_channel = service.getServiceChannelNumber();
                service = (DVBService) favServiceList.elementAt(1);
                slot_1_channel = service.getServiceChannelNumber();
                service = (DVBService) favServiceList.elementAt(2);
                slot_2_channel = service.getServiceChannelNumber();
                listSize = favServiceList.size();

                favServiceList.SetFavouriteService(service1, slotNum);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                if (favServiceList.size() == listSize) {
                    service = (DVBService) favServiceList.elementAt(0);
                    if (slot_1_channel == service.getServiceChannelNumber()) {
                        service = (DVBService) favServiceList.elementAt(1);
                        if (slot_0_channel == service.getServiceChannelNumber()) {
                            service = (DVBService) favServiceList.elementAt(2);
                            if (slot_2_channel == service.getServiceChannelNumber()) {
                                status = true;
                            }
                        }
                    }
                }
            } else {
                TestLog.debug("Scenario 3: Insufficient services: testcase ERROR");
                error = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 3: Exception: " + e.getMessage());
        }
        return new ScenarioResult(status, error);
    }

    // Scenario 4: TestCase14
    private ScenarioResult testCase14() {
        int userIndex = 0;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        UserManager userManager = UserManager.getInstance();
        User user = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBService service;
        boolean status = false;
        boolean error = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);
            favServiceFilter.setFilterType(favouriteListType);
            list = userManager.getUserList();
            user = (User) list.elementAt(userIndex);
            if (user != null && service != null) {
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                try {
                    favServiceList.SetFavouriteService(service);
                    user.setFavouriteServiceList(favServiceList);
                    user.commit();
                } catch (InvalidFilterException e) {
                    TestLog.info("Scenario 4: InvalidFilterException occurred, test case passed");
                    status = true;
                }
            } else {
                TestLog.debug("Scenario 4: Insufficient services: testcase ERROR");
                error = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 4: Exception: " + e.getMessage());
        }
        return new ScenarioResult(status, error);
    }

    public void unInit() {
        TestLog.debug("S15_T3_FavouriteService: unInit()");
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        try {
            remover.removeAllFavouriteServices();
        } catch (IllegalStateException e) {
            TestLog.info("Err in unInit: " + e.getMessage());
            setResult(FAIL);
        } catch (NoSuchElementException e) {
            TestLog.info("Err in unInit: " + e.getMessage());
            setResult(FAIL);
        } catch (PersistentStoreException e) {
            TestLog.info("Err in unInit: " + e.getMessage());
            setResult(FAIL);
        } catch (InvalidParameterException e) {
            TestLog.info("Err in unInit: " + e.getMessage());
            setResult(FAIL);
        } catch (InvalidFilterException e) {
            TestLog.info("Err in unInit: " + e.getMessage());
            setResult(FAIL);
        }
    }
}