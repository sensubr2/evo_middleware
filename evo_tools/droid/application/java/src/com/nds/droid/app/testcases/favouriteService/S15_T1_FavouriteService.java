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

public class S15_T1_FavouriteService extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
        TestLog.debug("Inside S15_T1_FavouriteService: init()");
        try {
            status = removefevServices.removeAllFavouriteServices();
        } catch (Exception e) {
            TestLog.debug("ERR: Exception occurred in init");
            e.printStackTrace();
        }
        return status;
    }

    public void execute() {
        boolean overallStatus = true;

        // --- TestCase1 Scenario ---
        boolean tc1Status = false;
        try {
            /*
             * TestCase1: Retrieve the super user favourite service list using the
             * filter LIST_TYPE_ALL and set a service as favourite.
             * Pass scenario: API SetFavouriteService(service) should succeed.
             * If the service is favourite service for super user and
             * this service is not favourite service for other user
             * then set the status as true (to mark test case as pass).
             */
            int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
            int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
            int userIndex = 0;
            FavouriteServiceList favServiceList = null;
            FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            UserManager userManager = UserManager.getInstance();
            SuperUser superUser = userManager.getSuperUser();
            UserList list = userManager.getUserList();
            User user = (list.size() != 0) ? (User) list.elementAt(userIndex) : null;
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            DVBService service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            if (superUser != null && user != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
                    favServiceList.SetFavouriteService(service);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
                if ((userManager.isFavouriteChannel(superUser.getID(), service))
                        && (!userManager.isFavouriteChannel(user.getID(), service))) {
                    tc1Status = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception in TestCase1 scenario");
            e.printStackTrace();
        }
        TestLog.debug("TestCase1 scenario result: " + (tc1Status ? "PASS" : "FAIL"));
        overallStatus &= tc1Status;

        // --- TestCase2 Scenario ---
        boolean tc2Status = false;
        try {
            /*
             * TestCase2: Retrieve the favourite service list using the
             * filter LIST_TYPE_ALL for non super user and set a service as favourite.
             * Pass scenario: API SetFavouriteService(service) should throw InvalidFilterException.
             */
            int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
            int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
            int userIndex = 0;
            UserManager userManager = UserManager.getInstance();
            UserList list = userManager.getUserList();
            User user = (User) list.elementAt(userIndex);
            FavouriteServiceList favServiceList = null;
            FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            DVBService service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            favServiceFilter.setFilterType(favouriteListType);

            if (user != null) {
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);

                if (!userManager.isFavouriteChannel(user.getID(), service)) {
                    try {
                        favServiceList.SetFavouriteService(service);
                        user.setFavouriteServiceList(favServiceList);
                        user.commit();
                    } catch (InvalidFilterException e) {
                        TestLog.info("InvalidFilterException occurred, test case passed");
                        tc2Status = true;
                    }
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception in TestCase2 scenario");
            e.printStackTrace();
        }
        TestLog.debug("TestCase2 scenario result: " + (tc2Status ? "PASS" : "FAIL"));
        overallStatus &= tc2Status;

        // --- TestCase3 Scenario ---
        boolean tc3Status = false;
        try {
            /*
             * TestCase3: Retrive the super user favourite service list using the
             * filter LIST_TYPE_FAVOURITE and set a service as favourite.
             * Pass scenario: API SetFavouriteService(service) should succeed.
             * If the service is favourite service for super user and
             * this service is not favourite service for other user
             * then set the status as true (to mark test case as pass).
             */
            int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
            int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
            int userIndex = 0;
            FavouriteServiceList favServiceList = null;
            FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            UserManager userManager = UserManager.getInstance();
            SuperUser superUser = userManager.getSuperUser();
            UserList list = userManager.getUserList();
            User user = (User) list.elementAt(userIndex);
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            DVBService service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            favServiceFilter.setFilterType(favouriteListType);

            if (superUser != null && user != null) {
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
                    favServiceList.SetFavouriteService(service);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
                if ((userManager.isFavouriteChannel(superUser.getID(), service))
                        && (!userManager.isFavouriteChannel(user.getID(), service))) {
                    tc3Status = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception in TestCase3 scenario");
            e.printStackTrace();
        }
        TestLog.debug("TestCase3 scenario result: " + (tc3Status ? "PASS" : "FAIL"));
        overallStatus &= tc3Status;

        // --- TestCase4 Scenario ---
        boolean tc4Status = false;
        try {
            /*
             * TestCase4: Retrieve the favourite service list using the
             * filter LIST_TYPE_FAVOURITE for non super user and set a service as favourite.
             * Pass scenario: API SetFavouriteService(service) should succeed.
             * If the service is a favourite service for user1 and
             * it is not favourite for any other user mark the test
             * case as pass.
             */
            int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
            int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
            int userIndex = 0;
            UserManager userManager = UserManager.getInstance();
            UserList list = userManager.getUserList();
            User user1 = (User) list.elementAt(userIndex);
            User user2 = (list.size() > 1) ? (User) list.elementAt(userIndex + 1) : null;
            FavouriteServiceList favServiceList = null;
            FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            DVBService service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            favServiceFilter.setFilterType(favouriteListType);

            if (user1 != null) {
                favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(favServiceFilter);

                if (!userManager.isFavouriteChannel(user1.getID(), service)) {
                    favServiceList.SetFavouriteService(service);
                    user1.setFavouriteServiceList(favServiceList);
                    user1.commit();
                }
				/*
		         * If the service is a favourite service for user1 and 
		         * it is not favourite for any other user mark the test
		         * case as pass.
		         */
                if (userManager.isFavouriteChannel(user1.getID(), service)) {
                    if (user2 != null) {
                        if (!userManager.isFavouriteChannel(user2.getID(), service)) {
                            tc4Status = true;
                        }
                    } else {
                        tc4Status = true;
                    }
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception in TestCase4 scenario");
            e.printStackTrace();
        }
        TestLog.debug("TestCase4 scenario result: " + (tc4Status ? "PASS" : "FAIL"));
        overallStatus &= tc4Status;

        // Set overall result
        if (overallStatus) {
            setResult(PASS);
        } else {
            setResult(FAIL);
        }
    }

    public void unInit() {
        FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
        try {
            removefevServices.removeAllFavouriteServices();
        } catch (Exception e) {
            TestLog.info("Err in unInit: " + e.getMessage());
            setResult(FAIL);
        }
        TestLog.debug("Inside S15_T1_FavouriteService: unInit()");
    }
}