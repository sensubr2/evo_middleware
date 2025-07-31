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
 * S15_T6_FavouriteService: Merged L3 Favourite Service Test
 * Covers:
 *  - TestCase25: Super user, LIST_TYPE_FAVOURITE_UNIQUE, remove(slot_num)
 *  - TestCase26: Super user, LIST_TYPE_FAVOURITE, remove(slotNum)
 *  - TestCase27: Super user, LIST_TYPE_ALL, remove(slotNum)
 *  - TestCase28: Non-super user, LIST_TYPE_FAVOURITE, remove(slotNum)
 */
public class S15_T6_FavouriteService extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        TestLog.debug("S15_T6_FavouriteService: init()");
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

        // --- Scenario 1: TestCase25 ---
        TestLog.debug("S15_T6: Scenario 1 - Super user, LIST_TYPE_FAVOURITE_UNIQUE, remove(slot_num)");
        boolean scenario1Passed = false;
        try {
            scenario1Passed = testCase25();
        } catch (Exception e) {
            TestLog.debug("Scenario 1 Exception: " + e.getMessage());
        }
        allPassed &= scenario1Passed;

        // --- Scenario 2: TestCase26 ---
        TestLog.debug("S15_T6: Scenario 2 - Super user, LIST_TYPE_FAVOURITE, remove(slotNum)");
        boolean scenario2Passed = false;
        try {
            scenario2Passed = testCase26();
        } catch (Exception e) {
            TestLog.debug("Scenario 2 Exception: " + e.getMessage());
        }
        allPassed &= scenario2Passed;

        // --- Scenario 3: TestCase27 ---
        TestLog.debug("S15_T6: Scenario 3 - Super user, LIST_TYPE_ALL, remove(slotNum)");
        boolean scenario3Passed = false;
        try {
            scenario3Passed = testCase27();
        } catch (Exception e) {
            TestLog.debug("Scenario 3 Exception: " + e.getMessage());
        }
        allPassed &= scenario3Passed;

        // --- Scenario 4: TestCase28 ---
        TestLog.debug("S15_T6: Scenario 4 - Non-super user, LIST_TYPE_FAVOURITE, remove(slotNum)");
        boolean scenario4Passed = false;
        try {
            scenario4Passed = testCase28();
        } catch (Exception e) {
            TestLog.debug("Scenario 4 Exception: " + e.getMessage());
        }
        allPassed &= scenario4Passed;

        setResult(allPassed ? PASS : FAIL);
    }

    // Scenario 1: TestCase25
    private boolean testCase25() {
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
        UserManager userManager = UserManager.getInstance();
        SuperUser superUser = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        int slotNo = 0;
        boolean status = false;
        boolean test = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            superUser = userManager.getSuperUser();

            if (superUser != null) {
                favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                superUser.setFavouriteServiceList(favServiceList);
                superUser.commit();
            }

            if (superUser != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (favServiceList.size() > 0) {
                    test = true;
                    favServiceList.remove(slotNo);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
            }
        } catch (InvalidFilterException e) {
            TestLog.info("Scenario 1: InvalidFilterException occurred, test case passed");
            if (test) status = true;
        } catch (Exception e) {
            TestLog.debug("Scenario 1: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 2: TestCase26
    private boolean testCase26() {
        int slotNum = 0;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        UserManager userManager = UserManager.getInstance();
        SuperUser superUser = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        boolean status = false;
        boolean test = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            superUser = userManager.getSuperUser();
            favServiceFilter.setFilterType(favouriteListType);

            if (superUser != null) {
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                superUser.setFavouriteServiceList(favServiceList);
                superUser.commit();

                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (favServiceList.size() > 0) {
                    test = true;
                    favServiceList.remove(slotNum);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
            }
        } catch (InvalidFilterException e) {
            TestLog.info("Scenario 2: InvalidFilterException occurred, test case passed");
            if (test) status = true;
        } catch (Exception e) {
            TestLog.debug("Scenario 2: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 3: TestCase27
    private boolean testCase27() {
        int userIndex = 1;
        int slotNum = 0;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
        UserManager userManager = UserManager.getInstance();
        SuperUser superUser = null;
        User user = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        boolean status = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            superUser = userManager.getSuperUser();
            list = userManager.getUserList();

            if (list.size() > 1) {
                user = (User) list.elementAt(userIndex);
            }

            if (user != null) {
                favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }

            if (superUser != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);

                if (favServiceList.size() > 0) {
                    favServiceList.remove(slotNum);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
            }

            if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
                if (user != null) {
                    if (!userManager.isFavouriteChannel(user.getID(), service)) {
                        status = true;
                    }
                } else {
                    status = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 3: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 4: TestCase28
    private boolean testCase28() {
        int userIndex = 0;
        int slotNum = 0;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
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

            favServiceFilter.setFilterType(favouriteListType);

            if (user != null) {
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();

                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);

                if (favServiceList.size() > 0) {
                    test = true;
                    favServiceList.remove(slotNum);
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
        TestLog.debug("S15_T6_FavouriteService: unInit()");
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