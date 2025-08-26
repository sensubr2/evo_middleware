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
 * S15_T5_FavouriteService: Merged L3 Favourite Service Test
 * Covers:
 *  - TestCase20: Super user, LIST_TYPE_ALL, remove(service)
 *  - TestCase21: Non-super user, LIST_TYPE_ALL, remove(service)
 *  - TestCase22: Non-super user, LIST_TYPE_FAVOURITE, remove(service)
 *  - TestCase23: Super user, LIST_TYPE_FAVOURITE, remove(service)
 */
public class S15_T5_FavouriteService extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        TestLog.debug("S15_T5_FavouriteService: init()");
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

        // --- Scenario 1: TestCase20 ---
        TestLog.debug("S15_T5: Scenario 1 - Super user, LIST_TYPE_ALL, remove(service)");
        boolean scenario1Passed = false;
        try {
            scenario1Passed = testCase20();
        } catch (Exception e) {
            TestLog.debug("Scenario 1 Exception: " + e.getMessage());
        }
        allPassed &= scenario1Passed;

        // --- Scenario 2: TestCase21 ---
        TestLog.debug("S15_T5: Scenario 2 - Non-super user, LIST_TYPE_ALL, remove(service)");
        boolean scenario2Passed = false;
        try {
            scenario2Passed = testCase21();
        } catch (Exception e) {
            TestLog.debug("Scenario 2 Exception: " + e.getMessage());
        }
        allPassed &= scenario2Passed;

        // --- Scenario 3: TestCase22 ---
        TestLog.debug("S15_T5: Scenario 3 - Non-super user, LIST_TYPE_FAVOURITE, remove(service)");
        boolean scenario3Passed = false;
        try {
            scenario3Passed = testCase22();
        } catch (Exception e) {
            TestLog.debug("Scenario 3 Exception: " + e.getMessage());
        }
        allPassed &= scenario3Passed;

        // --- Scenario 4: TestCase23 ---
        TestLog.debug("S15_T5: Scenario 4 - Super user, LIST_TYPE_FAVOURITE, remove(service)");
        boolean scenario4Passed = false;
        try {
            scenario4Passed = testCase23();
        } catch (Exception e) {
            TestLog.debug("Scenario 4 Exception: " + e.getMessage());
        }
        allPassed &= scenario4Passed;

        setResult(allPassed ? PASS : FAIL);
    }

    // Scenario 1: TestCase20
    private boolean testCase20() {
        int userIndex = 0;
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
            user = (User) list.elementAt(userIndex);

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
                favServiceList.SetFavouriteService(service);
                if (favServiceList.size() > 0) {
                    favServiceList.remove(service);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
            }

            if ((!userManager.isFavouriteChannel(superUser.getID(), service))
                    && (!userManager.isFavouriteChannel(user.getID(), service))) {
                status = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 1: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 2: TestCase21
    private boolean testCase21() {
        int userIndex = 1;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
        UserManager userManager = UserManager.getInstance();
        User user1 = null;
        User user2 = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        DVBService service;
        boolean status = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            list = userManager.getUserList();

            if (list.size() >= 3) {
                user1 = (User) list.elementAt(userIndex);
                user2 = (User) list.elementAt(userIndex + 1);

                if (user1 != null) {
                    favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                    favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(favServiceFilter);
                    favServiceList.SetFavouriteService(service);
                    user1.setFavouriteServiceList(favServiceList);
                    user1.commit();
                }

                if (user2 != null) {
                    favServiceList = (FavouriteServiceList) user2.getFavouriteServiceList(favServiceFilter);
                    favServiceList.SetFavouriteService(service);
                    user2.setFavouriteServiceList(favServiceList);
                    user2.commit();
                }

                if (user1 != null) {
                    favServiceFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                    favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(favServiceFilter);

                    if (favServiceList.size() > 0) {
                        favServiceList.remove(service);
                        user1.setFavouriteServiceList(favServiceList);
                        user1.commit();
                    }
                }

                if (!userManager.isFavouriteChannel(user1.getID(), service)) {
                    if (user2 != null) {
                        if (userManager.isFavouriteChannel(user2.getID(), service)) {
                            status = true;
                        }
                    } else {
                        status = true;
                    }
                }
            } else {
                TestLog.info("Multi user support is not available, marking the test case as pass");
                status = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 2: Exception: " + e.getMessage());
        }
        return status;
    }

    // Scenario 3: TestCase22
    private boolean testCase22() {
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        int userIndex = 0;
        DVBService service;
        UserManager userManager = UserManager.getInstance();
        User user1 = null;
        User user2 = null;
        UserList list = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        boolean status = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            list = userManager.getUserList();
            user1 = (User) list.elementAt(userIndex);

            if (list.size() > 1) {
                user2 = (User) list.elementAt(userIndex + 1);
            }

            favServiceFilter.setFilterType(favouriteListType);

            if (user1 != null) {
                favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user1.setFavouriteServiceList(favServiceList);
                user1.commit();
            }

            if (user2 != null) {
                favServiceList = (FavouriteServiceList) user2.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user2.setFavouriteServiceList(favServiceList);
                user2.commit();
            }

            if (user1 != null) {
                favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(favServiceFilter);
                if (favServiceList.size() > 0) {
                    favServiceList.remove(service);
                    user1.setFavouriteServiceList(favServiceList);
                    user1.commit();
                }
            }

            if (!userManager.isFavouriteChannel(user1.getID(), service)) {
                if (user2 != null) {
                    if (userManager.isFavouriteChannel(user2.getID(), service)) {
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

    // Scenario 4: TestCase23
    private boolean testCase23() {
        int userIndex = 1;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        UserManager userManager = UserManager.getInstance();
        SuperUser superUser = null;
        User user = null;
        UserList userList = null;
        FavouriteServiceList favServiceList = null;
        FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        DVBService service;
        DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
        boolean status = false;

        try {
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            service = (DVBService) SIManager.getInstance().getService(serviceFilter);

            superUser = userManager.getSuperUser();
            userList = userManager.getUserList();
            if ((userList.size() > 1) && (userList != null)) {
                user = (User) userList.elementAt(userIndex);
            }

            if (superUser != null) {
                favServiceFilter.setFilterType(favouriteListType);
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                superUser.setFavouriteServiceList(favServiceList);
                superUser.commit();
            }

            if (user != null) {
                favServiceList = (FavouriteServiceList) user.getFavouriteServiceList(favServiceFilter);
                favServiceList.SetFavouriteService(service);
                user.setFavouriteServiceList(favServiceList);
                user.commit();
            }

            if (superUser != null) {
                favServiceList = (FavouriteServiceList) superUser.getFavouriteServiceList(favServiceFilter);
                if (favServiceList.size() > 0) {
                    favServiceList.remove(service);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
            }

            if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
                if (user != null) {
                    if (userManager.isFavouriteChannel(user.getID(), service)) {
                        status = true;
                    }
                } else {
                    status = true;
                }
            }
        } catch (Exception e) {
            TestLog.debug("Scenario 4: Exception: " + e.getMessage());
        }
        return status;
    }

    public void unInit() {
        TestLog.debug("S15_T5_FavouriteService: unInit()");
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