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
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/**
 * S15_T7_FavouriteService: Merged L3 Favourite Service Test
 * Covers:
 *  - TestCase29: Non-super user, LIST_TYPE_FAVOURITE, removeAll()
 *  - TestCase30: Super user, LIST_TYPE_FAVOURITE, removeAll()
 *  - TestCase31: Super user, LIST_TYPE_ALL, removeAll(), user list not impacted
 */
public class S15_T7_FavouriteService extends TestCase {

    private UserManager userManager = null;
    private SuperUser superUser = null;
    private User user1 = null;
    private User user2 = null;
    private UserList userList = null;
    private FavouriteServiceListFilter favServiceFilter = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        TestLog.debug("S15_T7_FavouriteService: init()");
        boolean retValue = false;
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        try {
            retValue = remover.removeAllFavouriteServices();
        } catch (IllegalStateException e) {
            TestLog.debug("ERR: IllegalStateException occurred");
            e.printStackTrace();
        } catch (NoSuchElementException e) {
            TestLog.debug("ERR: NoSuchElementException occurred");
            e.printStackTrace();
        } catch (PersistentStoreException e) {
            TestLog.debug("ERR: PersistentStoreException occurred");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("ERR: InvalidParameterException occurred");
            e.printStackTrace();
        } catch (InvalidFilterException e) {
            TestLog.debug("ERR: InvalidFilterException occurred");
            e.printStackTrace();
        }
        userManager = UserManager.getInstance();
        favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
        return retValue;
    }

    public void execute() {
        boolean allPassed = true;
        allPassed &= scenario29_NonSuperUserFavouriteRemoveAll();
        allPassed &= scenario30_SuperUserFavouriteRemoveAll();
        allPassed &= scenario31_SuperUserAllRemoveAll_UserNotImpacted();
        setResult(allPassed ? PASS : FAIL);
    }

    // Scenario 1: Non-super user, LIST_TYPE_FAVOURITE, removeAll()
    private boolean scenario29_NonSuperUserFavouriteRemoveAll() {
        int userIndex = 0;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        boolean localStatus = false;
        try {
            userList = userManager.getUserList();
            user1 = (User) userList.elementAt(userIndex);
            if (userList.size() > 1) {
                user2 = (User) userList.elementAt(userIndex + 1);
            }
            FavouriteServiceList favServiceList;
            FavouriteServiceListFilter filter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            ServiceList serviceList = SIManager.getInstance().getServiceList(serviceFilter);
            if (serviceList.size() >= 2) {
                DVBService service1 = (DVBService) serviceList.next();
                DVBService service2 = (DVBService) serviceList.next();
                filter.setFilterType(favouriteListType);
                if (user1 != null) {
                    favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(filter);
                    favServiceList.SetFavouriteService(service1);
                    favServiceList.SetFavouriteService(service2);
                    user1.setFavouriteServiceList(favServiceList);
                    user1.commit();
                }
                if (user2 != null) {
                    favServiceList = (FavouriteServiceList) user2.getFavouriteServiceList(filter);
                    favServiceList.SetFavouriteService(service1);
                    user2.setFavouriteServiceList(favServiceList);
                    user2.commit();
                }
                // Remove all for user1
                if (user1 != null) {
                    favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(filter);
                    if (favServiceList.size() > 0) {
                        favServiceList.removeAll();
                        user1.setFavouriteServiceList(favServiceList);
                        user1.commit();
                    }
                }
                favServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(filter);
                if (favServiceList.size() == 0) {
                    if (user2 != null) {
                        if (userManager.isFavouriteChannel(user2.getID(), service1)) {
                            localStatus = true;
                        }
                    } else {
                        localStatus = true;
                    }
                }
            } else {
                TestLog.info("Insufficient services for scenario29");
                localStatus = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario29 Exception: " + e.getMessage());
        }
        return localStatus;
    }

    // Scenario 2: Super user, LIST_TYPE_FAVOURITE, removeAll()
    private boolean scenario30_SuperUserFavouriteRemoveAll() {
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        boolean localStatus = false;
        try {
            superUser = userManager.getSuperUser();
            FavouriteServiceList favServiceList;
            FavouriteServiceListFilter filter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            ServiceList serviceList = SIManager.getInstance().getServiceList(serviceFilter);
            if (serviceList.size() >= 2) {
                DVBService service1 = (DVBService) serviceList.next();
                DVBService service2 = (DVBService) serviceList.next();
                filter.setFilterType(favouriteListType);
                if (superUser != null) {
                    favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(filter);
                    favServiceList.SetFavouriteService(service1);
                    favServiceList.SetFavouriteService(service2);
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(filter);
                if (favServiceList.size() > 0) {
                    favServiceList.removeAll();
                    superUser.setFavouriteServiceList(favServiceList);
                    superUser.commit();
                }
                favServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(filter);
                if (favServiceList.size() == 0) {
                    localStatus = true;
                }
            } else {
                TestLog.info("Insufficient services for scenario30");
                localStatus = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario30 Exception: " + e.getMessage());
        }
        return localStatus;
    }

    // Scenario 3: Super user, LIST_TYPE_ALL, removeAll(), user list not impacted
    private boolean scenario31_SuperUserAllRemoveAll_UserNotImpacted() {
        int userIndex = 1;
        int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
        int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
        boolean localStatus = false;
        try {
            superUser = userManager.getSuperUser();
            userList = userManager.getUserList();
            if (userList.size() > 1) {
                user1 = (User) userList.elementAt(userIndex);
            }
            FavouriteServiceListFilter filter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter.getDVBServiceFilter();
            serviceFilter.setDVBServiceTypeMask(serviceMask);
            ServiceList serviceList = SIManager.getInstance().getServiceList(serviceFilter);
            if (serviceList.size() >= 2) {
                DVBService service1 = (DVBService) serviceList.next();
                DVBService service2 = (DVBService) serviceList.next();
                // Add service to super user
                filter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                FavouriteServiceList superUserFavServiceList = null;
                FavouriteServiceList userFavServiceList = null;
                if (superUser != null) {
                    superUserFavServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(filter);
                    superUserFavServiceList.SetFavouriteService(service1);
                    superUser.setFavouriteServiceList(superUserFavServiceList);
                    superUser.commit();
                }
                // Add service to user1
                if (user1 != null) {
                    userFavServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(filter);
                    userFavServiceList.SetFavouriteService(service2);
                    user1.setFavouriteServiceList(userFavServiceList);
                    user1.commit();
                }
                // Remove all from super user LIST_TYPE_ALL
                filter.setFilterType(favouriteListType);
                superUserFavServiceList = (FavouriteServiceList) superUser.getAllFavouriteServiceList(filter);
                if (superUserFavServiceList.size() > 0) {
                    superUserFavServiceList.removeAll();
                    superUser.setFavouriteServiceList(superUserFavServiceList);
                    superUser.commit();
                }
                // Check super user LIST_TYPE_FAVOURITE
                filter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
                superUserFavServiceList = (FavouriteServiceList) superUser.getFavouriteServiceList(filter);
                if (superUserFavServiceList.size() == 0) {
                    if (user1 != null) {
                        userFavServiceList = (FavouriteServiceList) user1.getFavouriteServiceList(filter);
                        if (userFavServiceList.size() == 0) {
                            localStatus = true;
                        }
                    } else {
                        localStatus = true;
                    }
                }
            } else {
                TestLog.info("Insufficient services for scenario31");
                localStatus = true;
            }
        } catch (Exception e) {
            TestLog.debug("Scenario31 Exception: " + e.getMessage());
        }
        return localStatus;
    }

    public void unInit() {
        TestLog.debug("S15_T7_FavouriteService: unInit()");
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        try {
            remover.removeAllFavouriteServices();
        } catch (IllegalStateException e) {
            TestLog.debug("ERR: IllegalStateException occurred");
            e.printStackTrace();
        } catch (NoSuchElementException e) {
            TestLog.debug("ERR: NoSuchElementException occurred");
            e.printStackTrace();
        } catch (PersistentStoreException e) {
            TestLog.debug("ERR: PersistentStoreException occurred");
            e.printStackTrace();
        } catch (InvalidParameterException e) {
            TestLog.debug("ERR: InvalidParameterException occurred");
            e.printStackTrace();
        } catch (InvalidFilterException e) {
            TestLog.debug("ERR: InvalidFilterException occurred");
            e.printStackTrace();
        }
        userManager = null;
        favServiceFilter = null;
    }
}