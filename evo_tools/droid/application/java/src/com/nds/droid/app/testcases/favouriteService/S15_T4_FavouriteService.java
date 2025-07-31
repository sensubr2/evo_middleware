package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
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
 * S15_T4_FavouriteService: Merged L3 Favourite Service Test
 * Covers:
 *  - TestCase16: Non-super user, LIST_TYPE_FAVOURITE_UNIQUE, SetFavouriteService(service, slot)
 *  - TestCase17: Super user, LIST_TYPE_FAVOURITE_UNIQUE, SetFavouriteService(service, slot)
 *  - TestCase18: Non-super user, LIST_TYPE_FAVOURITE_UNIQUE, remove(service)
 *  - TestCase19: Super user, LIST_TYPE_FAVOURITE_UNIQUE, remove(service)
 */
public class S15_T4_FavouriteService extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        TestLog.debug("S15_T4_FavouriteService: init()");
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

        // --- Scenario 1: TestCase16 ---
        TestLog.debug("S15_T4: Scenario 1 - Non-super user, LIST_TYPE_FAVOURITE_UNIQUE, SetFavouriteService(service, slot)");
        boolean scenario1Passed = false;
        try {
            scenario1Passed = testCase16();
        } catch (Exception e) {
            TestLog.debug("Scenario 1 Exception: " + e.getMessage());
        }
        allPassed &= scenario1Passed;

        // --- Scenario 2: TestCase17 ---
        TestLog.debug("S15_T4: Scenario 2 - Super user, LIST_TYPE_FAVOURITE_UNIQUE, SetFavouriteService(service, slot)");
        boolean scenario2Passed = false;
        try {
            scenario2Passed = testCase17();
        } catch (Exception e) {
            TestLog.debug("Scenario 2 Exception: " + e.getMessage());
        }
        allPassed &= scenario2Passed;

        // --- Scenario 3: TestCase18 ---
        TestLog.debug("S15_T4: Scenario 3 - Non-super user, LIST_TYPE_FAVOURITE_UNIQUE, remove(service)");
        boolean scenario3Passed = false;
        try {
            scenario3Passed = testCase18();
        } catch (Exception e) {
            TestLog.debug("Scenario 3 Exception: " + e.getMessage());
        }
        allPassed &= scenario3Passed;

        // --- Scenario 4: TestCase19 ---
        TestLog.debug("S15_T4: Scenario 4 - Super user, LIST_TYPE_FAVOURITE_UNIQUE, remove(service)");
        boolean scenario4Passed = false;
        try {
            scenario4Passed = testCase19();
        } catch (Exception e) {
            TestLog.debug("Scenario 4 Exception: " + e.getMessage());
        }
        allPassed &= scenario4Passed;

        setResult(allPassed ? PASS : FAIL);
    }

    // Scenario 1: TestCase16
    private boolean testCase16() {
        int userIndex = 0;
        int slotNo = 0;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        UserManager userManager = UserManager.getInstance();
        User user = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        boolean status = false;
        boolean test = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);
            list = userManager.getUserList();
            user = (User) list.elementAt(userIndex);

            if (user != null) {
                favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }

            if (user != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                test = true;
                favServiceList.SetFavouriteService(service, slotNo);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }
        } catch (InvalidFilterException e) {
            TestLog.info("Scenario 1: InvalidFilterException occurred, test case passed");
            if (test) status = true;
        } catch (Exception e) {
            TestLog.debug("Scenario 1: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 2: TestCase17
    private boolean testCase17() {
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int slotNo = 0;
        DVBService service;
        UserManager userManager = UserManager.getInstance();
        SuperUser user = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        boolean status = false;
        boolean test = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);
            user = userManager.getSuperUser();

            if (user != null) {
                favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }

            if (user != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                test = true;
                favServiceList.SetFavouriteService(service, slotNo);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }
        } catch (InvalidFilterException e) {
            TestLog.info("Scenario 2: InvalidFilterException occurred, test case passed");
            if (test) status = true;
        } catch (Exception e) {
            TestLog.debug("Scenario 2: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 3: TestCase18
    private boolean testCase18() {
        int userIndex = 0;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        UserManager userManager = UserManager.getInstance();
        User user = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        boolean status = false;
        boolean test = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);
            list = userManager.getUserList();
            user = (User) list.elementAt(userIndex);

            if (user != null) {
                favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }

            if (user != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                if (favServiceList.size() > 0) {
                    test = true;
                    favServiceList.remove(service);
                    user.setFavouriteServiceList(favServiceList);
                    user.commit();
                }
            }
        } catch (InvalidFilterException e) {
            TestLog.info("Scenario 3: InvalidFilterException occurred, test case passed");
            if (test) status = true;
        } catch (Exception e) {
            TestLog.debug("Scenario 3: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 4: TestCase19
    private boolean testCase19() {
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        UserManager userManager = UserManager.getInstance();
        SuperUser user = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        boolean status = false;
        boolean test = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);
            user = userManager.getSuperUser();

            if (user != null) {
                favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }

            if (user != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                if (favServiceList.size() > 0) {
                    test = true;
                    favServiceList.remove(service);
                    user.setFavouriteServiceList(favServiceList);
                    user.commit();
                }
            }
        } catch (InvalidFilterException e) {
            TestLog.info("Scenario 4: InvalidFilterException occurred, test case passed");
            if (test) status = true;
        } catch (Exception e) {
            TestLog.debug("Scenario 4: Exception: " + e.getMessage());
        }
        return status;
    }

    public void unInit() {
        TestLog.debug("S15_T4_FavouriteService: unInit()");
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