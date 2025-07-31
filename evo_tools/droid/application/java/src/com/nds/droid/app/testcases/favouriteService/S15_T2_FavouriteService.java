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
import com.nds.epg.user.UserManager;

public class S15_T2_FavouriteService extends TestCase {

    private static final int RESULT_ERROR = 2;

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
        TestLog.debug("Inside S15_T2_FavouriteService: init()");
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
        boolean errorOccurred = false;

        // --- TestCase8 Scenario ---
        boolean tc8Status = false;
        try {
            /*
             * TestCase8: Retrieve the super user favourite service list using the
             * filter LIST_TYPE_ALL and set a service as favourite.
             * Pass scenario: API SetFavouriteService(service, slotNumber) should succeed.
             */
            int slotNo = 1;
            int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
            int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
            SuperUser superUser = null;
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            DVBService service;
            FavouriteServiceList favServiceList = null;
            FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            UserManager userManager = UserManager.getInstance();

            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);
            superUser = userManager.getSuperUser();
            favServiceFilter.setFilterType(favouriteListType);

            if (superUser != null) {
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
                    TestLog.debug("Setting as fav");
                    favServiceList.SetFavouriteService(service, slotNo);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
                if (userManager.isFavouriteChannel(superUser.getID(), service)) {
                    tc8Status = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception in TestCase8 scenario");
            e.printStackTrace();
        }
        TestLog.debug("TestCase8 scenario result: " + (tc8Status ? "PASS" : "FAIL"));
        overallStatus &= tc8Status;

        // --- TestCase10 Scenario ---
        boolean tc10Status = false;
        try {
            /*
             * TestCase10: Retrieve the super user favourite service list using the
             * filter LIST_TYPE_FAVOURITE and set a service as favourite.
             * Pass scenario: API SetFavouriteService(service, slotnumber) should throw InvalidFilterException.
             */
            int slotNum = 0;
            int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
            int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
            FavouriteServiceList favServiceList = null;
            FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            UserManager userManager = UserManager.getInstance();
            ServiceSelector serviceSelector = new ServiceSelector();
            SuperUser superUser = null;

            DVBService service2 = null;
            DVBService service1 = null;

            DVBServiceList serviceList = null;

            serviceList = (DVBServiceList) serviceSelector.createServiceList(serviceMask);

            if (serviceList.size() > 0) {
                service1 = (DVBService) serviceList.elementAt(0);
            }
            superUser = userManager.getSuperUser();
            favServiceFilter.setFilterType(favouriteListType);

            if (superUser != null) {
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (service1 != null) {
                    TestLog.debug("Adding service1 as favourite");
                    favServiceList.SetFavouriteService(service1);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }

                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (serviceList.size() > 1) {
                    service2 = (DVBService) serviceList.elementAt(1);
                }
                if (service2 != null) {
                    TestLog.debug("Adding service2 as favourite");
                    try {
                        favServiceList.SetFavouriteService(service2, slotNum);
                        superUser.setFavouriteServiceList(favServiceList);
                        superUser.commit();
                    } catch (InvalidFilterException e) {
                        TestLog.info("InvalidFilterException occurred: testcase PASS");
                        TestLog.info(e.getMessage());
                        tc10Status = true;
                    }
                }
                // Error handling: mark as error if insufficient services
                if ((service1 == null) || (service2 == null)) {
                    TestLog.debug("Insufficient services: testcase ERROR");
                    errorOccurred = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("ERR: Exception in TestCase10 scenario");
            e.printStackTrace();
        }
        TestLog.debug("TestCase10 scenario result: " + (tc10Status ? "PASS" : "FAIL"));
        overallStatus &= tc10Status;

        // Set overall result
        if (errorOccurred) {
            setResult(RESULT_ERROR);
        } else if (overallStatus) {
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
        TestLog.debug("Inside S15_T2_FavouriteService: unInit()");
    }
}