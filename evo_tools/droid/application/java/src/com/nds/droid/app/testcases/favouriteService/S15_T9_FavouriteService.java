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
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/**
 * S15_T9_FavouriteService: Merged L3 Favourite Service Test
 * Scenarios covered:
 *  1. Retrieve the favourite service list using LIST_TYPE_FAVOURITE for superuser. Insert a duplicate entry.
 *     Pass scenario: API SetFavouriteService(service) should succeed and there should not be repeated entry.
 *  2. Retrieve the favourite service list using LIST_TYPE_FAVOURITE_UNIQUE for super user and set a service as favourite.
 *     Pass scenario: API SetFavouriteService(service) should throw InvalidFilterException.
 *  3. Retrieve the favourite service list using LIST_TYPE_FAVOURITE_UNIQUE for any user. Remove all services from favourite service list.
 *     Pass scenario: API removeAll() should throw InvalidFilterException.
 */
public class S15_T9_FavouriteService extends TestCase {

    UserManager userManager = null;
    User user = null;
    UserList list = null;
    FavouriteServiceList favServiceList = null;
    FavouriteServiceListFilter favServiceFilter = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("Inside S15_T9_FavouriteService: init()");
        userManager = UserManager.getInstance();
        favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
        try {
            removefevServices.removeAllFavouriteServices();
        } catch (Exception e) {
            TestLog.debug("ERR: Exception occurred in removeAllFavouriteServices");
            e.printStackTrace();
        }
        return true;
    }

    public void execute() {
        boolean allPassed = true;

        // Scenario 1: Insert duplicate entry for superuser, should not increase list size
        TestLog.info("S15_T9_FavouriteService: Scenario 1 - Insert duplicate entry for superuser");
        boolean scenario1Passed = false;
        try {
            scenario1Passed = testSuperUserDuplicateFavouriteEntry();
        } catch (Exception e) {
            TestLog.debug("Scenario 1 Exception: " + e.getMessage());
        }
        allPassed = allPassed && scenario1Passed;

        // Scenario 2: Set favourite for superuser with LIST_TYPE_FAVOURITE_UNIQUE, should throw InvalidFilterException
        TestLog.info("S15_T9_FavouriteService: Scenario 2 - Set favourite for superuser with LIST_TYPE_FAVOURITE_UNIQUE");
        boolean scenario2Passed = false;
        try {
            scenario2Passed = testSuperUserFavouriteUniqueInvalidFilter();
        } catch (Exception e) {
            TestLog.debug("Scenario 2 Exception: " + e.getMessage());
        }
        allPassed = allPassed && scenario2Passed;

        // Scenario 3: Remove all services from favourite service list using LIST_TYPE_FAVOURITE_UNIQUE, should throw InvalidFilterException
        TestLog.info("S15_T9_FavouriteService: Scenario 3 - Remove all services from favourite service list using LIST_TYPE_FAVOURITE_UNIQUE");
        boolean scenario3Passed = false;
        try {
            scenario3Passed = testRemoveAllWithListTypeFavouriteUnique();
        } catch (Exception e) {
            TestLog.debug("Scenario 3 Exception: " + e.getMessage());
        }
        allPassed = allPassed && scenario3Passed;

        TestLog.info("Scenario 1 Passed: " + scenario1Passed);
        TestLog.info("Scenario 2 Passed: " + scenario2Passed);
        TestLog.info("Scenario 3 Passed: " + scenario3Passed);

        if (allPassed) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
    }

    // Scenario 1: Insert duplicate entry for superuser, should not increase list size
    private boolean testSuperUserDuplicateFavouriteEntry() {
        SuperUser user = null;
        FavouriteServiceList favServiceList = null;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        int listSize = -1;
        FavouriteServiceListFilter favServiceFilter = null;
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        DVBService service;
        boolean status = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);
            favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favServiceFilter.setFilterType(favouriteListType);
            user = userManager.getSuperUser();

            if (user != null) {
                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                listSize = favServiceList.size();

                // Insert duplicate entry
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);
                if (favServiceList.size() == listSize) {
                    status = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception occurred in testSuperUserDuplicateFavouriteEntry");
            e.printStackTrace();
        }
        return status;
    }

    // Scenario 2: Set favourite for superuser with LIST_TYPE_FAVOURITE_UNIQUE, should throw InvalidFilterException
    private boolean testSuperUserFavouriteUniqueInvalidFilter() {
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        SuperUser user = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        boolean status = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            favServiceFilter.setFilterType(favouriteListType);

            user = userManager.getSuperUser();

            if (user != null) {
                favServiceList = (FavouriteServiceList) user.getAllFavouriteServiceList(favServiceFilter);

                try {
                    favServiceList.SetFavouriteService(service);
                    user.setFavouriteServiceList(favServiceList);
                    user.commit();
                } catch (InvalidFilterException e) {
                    TestLog.info("InvalidFilterException occurred, test case passed");
                    status = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception occurred in testSuperUserFavouriteUniqueInvalidFilter");
            e.printStackTrace();
        }
        return status;
    }

    // Scenario 3: Remove all services from favourite service list using LIST_TYPE_FAVOURITE_UNIQUE, should throw InvalidFilterException
    private boolean testRemoveAllWithListTypeFavouriteUnique() {
        int userIndex = 0;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        FavouriteServiceListFilter favServiceFilterLocal = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        boolean status = false;

        try {
            list = userManager.getUserList();
            user = (User) list.elementAt(userIndex);

            favServiceFilterLocal.setFilterType(favouriteListType);
            favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilterLocal);

            try {
                favServiceList.removeAll();
            } catch (NoSuchElementException e) {
                TestLog.info("NoSuchElementException occurred, test case passed");
                status = true;
            } catch (InvalidFilterException e) {
                TestLog.info("InvalidFilterException occurred, test case passed");
                status = true;
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception occurred in testRemoveAllWithListTypeFavouriteUnique");
            e.printStackTrace();
        }
        return status;
    }

    public void unInit() {
        TestLog.info("Inside S15_T9_FavouriteService: unInit()");
        userManager = null;
        favServiceFilter = null;
    }
}