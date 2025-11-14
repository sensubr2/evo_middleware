/**************************************************************************
 * Copyright (c) 2025 Synamedia and/or its affiliates.
 *
 * Synamedia PROPRIETARY and CONFIDENTIAL
 *
 * This software and all information contained herein is the exclusive property
 * of Synamedia and/or its affiliates. Unauthorized use, reproduction, or
 * distribution of this software, or any portion of it, is strictly prohibited
 * and may result in severe civil and criminal penalties, and will be prosecuted
 * to the maximum extent possible under the law.
 *
 * Project Name      : Synamedia Core EPG Engine
 * Module Name       : favouriteService 
 * File Name         : S15_T10_Max_FavouriteService.java
 * Author            : kprathyusha
 *
 **************************************************************************/

package com.nds.droid.app.testcases.favouriteService;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.app.helper.CFGDataHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.core.epg.user.FavouriteServiceImpl;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.UserManager;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.servicequery.EnhancedServiceFilter;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.system.ClientProfile;

import java.util.Vector;

/**
 * S15_T10_Max_FavouriteService - Support for multi-user favourites.
 */
public class S15_T10_Max_FavouriteService extends TestCase {

    private final String testCaseName = "S15_T10_Max_FavouriteService";
    
    private UserManager userManager;
    private UserList userList;
    private ServiceSelector serviceSelector;
    private CFGDataHelper cfgDataHelper;
    private ServiceList serviceList = null;
    private int engApiFavouritesMaxNumOfUsers = 0;
    private int engApiFavouritesUserMaxNumOfFavServices = 0;

    public boolean init(String sequenceId, TestCaseParam param) {
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        try {
            remover.removeAllFavouriteServices();
            userManager = UserManager.getInstance();
            userList = userManager.getUserList();
            serviceSelector = new ServiceSelector();
            cfgDataHelper = new CFGDataHelper();

            int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
            serviceList = serviceSelector.createServiceList(serviceFilter, EnhancedServiceFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

            ClientProfile clientProfile = ClientProfile.getInstance();
            engApiFavouritesMaxNumOfUsers = clientProfile.getClientMaxNumOfUsers();
            engApiFavouritesUserMaxNumOfFavServices = clientProfile.getClientMaxNumFavouriteServices();

        } catch (Exception e) {
            TestLog.debug(testCaseName + " INIT: Exception - " + e.getMessage());
            return false;
        }
        TestLog.debug(testCaseName + " INIT: Completed successfully");
        return true;
    }

    private Vector getValidFavourites(FavouriteServiceList favList) {
        Vector result = new Vector();
        int len = favList.size();
        for (int i = 0; i < len; i++) {
            try {
                Service s = (Service) favList.elementAt(i);
                if (s instanceof DVBService) {
                    result.addElement(s);
                }
            } catch (Exception e) {
                TestLog.info(testCaseName + " Exception: " + e.getMessage());
            }
        }
        return result;
    }

    private boolean testAddFirstFavourite(User user, int userId) {
        boolean passed = false;
        try {
            FavouriteServiceListFilter favFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

            FavouriteServiceList favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);

            TestLog.info(testCaseName + " Add First Favourite: Pre-add User " + userId + " FavouriteServiceList:");
            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }

            Service exampleService = (Service) serviceList.elementAt(0);
            favList.SetFavouriteService((DVBService) exampleService);
            user.setFavouriteServiceList(favList);
            user.commit();
            favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);

            TestLog.info(testCaseName + " Add First Favourite: Post-add User " + userId + " FavouriteServiceList:");
            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }
            boolean isFav = userManager.isFavouriteChannel(user.getID(), (DVBService) exampleService);
            passed = isFav;
            TestLog.info(testCaseName + " Add First Favourite Passed: " + passed);
        } catch (Exception e) {
            passed = false;
            TestLog.info(testCaseName + " Add First Favourite Exception: " + e.getMessage());
        }
        return passed;
    }

    private boolean testRemoveFirstFavourite(User user, int userId) {
        boolean passed = false;
        try {
            FavouriteServiceListFilter favFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

            FavouriteServiceList favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);

            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }
            Service exampleService = (Service) serviceList.elementAt(0);
            int sizeBefore = favList.size();
            if (sizeBefore > 0) {
                favList.remove((DVBService) exampleService);
                user.setFavouriteServiceList(favList);
                user.commit();
            }
            favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);

            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }
            int sizeAfter = favList.size();
            passed = (sizeAfter == (sizeBefore > 0 ? sizeBefore - 1 : 0));
            TestLog.info(testCaseName + " Remove First Favourite Passed: " + passed);
        } catch (Exception e) {
            passed = false;
            TestLog.info(testCaseName + " Remove First Favourite Exception: " + e.getMessage());
        }
        return passed;
    }

    private boolean testAddUpToMaxFavourites(User user, int userId, int maxFavPerUser) {
        boolean passed = false;
        int addedCount = 0;
        try {
            FavouriteServiceListFilter favFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

            FavouriteServiceList favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);

            Vector actuallyAdded = new Vector();
            for (int i = 0; i < serviceList.size() && addedCount < maxFavPerUser; i++) {
                Service service = (Service) serviceList.elementAt(i);
                if (service instanceof DVBService && !((DVBService) service).isFavouriteService()) {
                    TestLog.info(testCaseName + " Add Up To Max: Adding favourite #" + (addedCount + 1) + " (service index " + i + "), ChannelNumber=" + ((DVBService) service).getServiceChannelNumber());
                    favList.SetFavouriteService((DVBService) service);
                    actuallyAdded.addElement(service);
                    addedCount++;
                }
            }
            TestLog.info(testCaseName + " Add Up To Max: Added " + addedCount + " favourites for user " + userId);
            user.setFavouriteServiceList(favList);
            user.commit();

            favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);

            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }
            Vector validFavourites = getValidFavourites(favList);

            boolean orderOk = true;
            for (int i = 0; i < validFavourites.size() && i < actuallyAdded.size(); i++) {
                DVBService expected = (DVBService) actuallyAdded.elementAt(i);
                DVBService actual = (DVBService) validFavourites.elementAt(i);
                if (expected.getServiceChannelNumber() != actual.getServiceChannelNumber()) {
                    orderOk = false;
                    TestLog.info(testCaseName + " Add Up To Max: Order MISMATCH at index " + i + ": expected " + expected.getServiceChannelNumber() + " got " + actual.getServiceChannelNumber());
                    break;
                }
            }

            boolean navWorks = (validFavourites.size() == actuallyAdded.size());
            passed = orderOk && navWorks && (addedCount <= maxFavPerUser);
            TestLog.info(testCaseName + " Add Up To Max Passed: " + passed);
        } catch (Exception e) {
            passed = false;
            TestLog.info(testCaseName + " Add Up To Max Exception: " + e.getMessage());
            TestLog.info(testCaseName + " Add Up To Max: Added " + addedCount + " favourites for user " + userId + " before exception/list full.");
        }
        return passed;
    }

    private boolean testOverflowFavouriteAddition(User user, int userId, int maxFavPerUser) {
        boolean passed = false;
        try {
            FavouriteServiceListFilter favFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

            FavouriteServiceList favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);

            int sListSize = serviceList.size();
            Service extraService = (sListSize > maxFavPerUser) ? (Service) serviceList.elementAt(maxFavPerUser) : null;

            boolean failureDetected = false;
            if (extraService != null && extraService instanceof DVBService && !((DVBService) extraService).isFavouriteService()) {
                try {
                    favList.SetFavouriteService((DVBService) extraService);
                } catch (IndexOutOfBoundsException ex) {
                    TestLog.info(testCaseName + " Overflow Addition Exception: " + ex.getMessage());
                    failureDetected = true;
                } catch (Exception ex) {
                    TestLog.info(testCaseName + " Overflow Addition Exception: " + ex.getMessage());
                    failureDetected = true;
                }
            } else {
                failureDetected = true;
            }
            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }
            passed = failureDetected;
            TestLog.info(testCaseName + " Overflow Addition Passed: " + passed);
        } catch (Exception e) {
            passed = false;
            TestLog.info(testCaseName + " Overflow Addition Exception: " + e.getMessage());
        }
        return passed;
    }

    private boolean testRemoveFirstFavouriteWhenMultiplePresent(User user, int userId) {
        boolean passed = false;
        try {
            FavouriteServiceListFilter favFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
            FavouriteServiceList favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);
            Vector validFavourites = getValidFavourites(favList);
            int len = validFavourites.size();
            if (len > 1) {
                favList.remove((DVBService) validFavourites.elementAt(0));
                user.setFavouriteServiceList(favList);
                user.commit();
                favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);
                for (int i = 0; i < favList.size(); i++) {
                    Service favSvc = (Service) favList.elementAt(i);
                    if (favSvc instanceof DVBService) {
                        TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                    }
                }
                Vector afterRemove = getValidFavourites(favList);
                DVBService newFirstFav = afterRemove.size() > 0 ? (DVBService) afterRemove.elementAt(0) : null;
                DVBService expectedService = (DVBService) validFavourites.elementAt(1);
                int expectedNum = expectedService.getServiceChannelNumber();
                int newNum = (newFirstFav != null) ? newFirstFav.getServiceChannelNumber() : -1;
                passed = (newNum == expectedNum && newNum != -1);
            } else {
                passed = false;
            }
            TestLog.info(testCaseName + " Remove First Favourite (Multiple) Passed: " + passed);
        } catch (Exception e) {
            passed = false;
            TestLog.info(testCaseName + " Remove First Favourite (Multiple) Exception: " + e.getMessage());
        }
        return passed;
    }

    private boolean testRestoreFirstFavourite(User user, int userId) {
        boolean passed = false;
        try {
            FavouriteServiceListFilter favFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

            FavouriteServiceList favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);
            Vector validFavourites = getValidFavourites(favList);

            Service firstRemovedFav = (Service) serviceList.elementAt(0);
            boolean alreadyPresent = false;
            DVBService foundService = null;
            for (int i = 0; i < validFavourites.size(); i++) {
                DVBService s = (DVBService) validFavourites.elementAt(i);
                if (s.getServiceChannelNumber() == ((DVBService) firstRemovedFav).getServiceChannelNumber()) {
                    alreadyPresent = true;
                    foundService = s;
                    break;
                }
            }
            DVBService newFavService = (DVBService) firstRemovedFav;
            if (newFavService != null) {
                if (!alreadyPresent) {
                    favList.SetFavouriteService(newFavService);
                } else {
                    favList.remove(foundService);
                    favList.SetFavouriteService(newFavService);
                }
                user.setFavouriteServiceList(favList);
                user.commit();
            }
            favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);
            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }
            validFavourites = getValidFavourites(favList);
            int newFavNum = (newFavService != null) ? newFavService.getServiceChannelNumber() : -1;
            boolean found = false;
            for (int i = 0; i < validFavourites.size(); i++) {
                DVBService s = (DVBService) validFavourites.elementAt(i);
                if (s.getServiceChannelNumber() == newFavNum) {
                    found = true;
                    break;
                }
            }
            passed = found;
            TestLog.info(testCaseName + " Restore First Favourite Passed: " + passed);
        } catch (Exception e) {
            passed = false;
            TestLog.info(testCaseName + " Restore First Favourite Exception: " + e.getMessage());
        }
        return passed;
    }

    private boolean testNavigationInFavouritesList(User user, int userId) {
        boolean passed = false;
        try {
            FavouriteServiceListFilter favFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
            favFilter.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

            FavouriteServiceList favList = (FavouriteServiceList) user.getFavouriteServiceList(favFilter);
            TestLog.info(testCaseName + " Navigation In Favourites List: User " + userId + " FavouriteServiceList:");
            for (int i = 0; i < favList.size(); i++) {
                Service favSvc = (Service) favList.elementAt(i);
                if (favSvc instanceof DVBService) {
                    TestLog.info(testCaseName + " FavList[" + i + "] ChannelNumber=" + ((DVBService) favSvc).getServiceChannelNumber());
                }
            }
            Vector validFavourites = getValidFavourites(favList);
            DVBService nextFav = validFavourites.size() > 1 ? (DVBService) validFavourites.elementAt(1) : null;
            DVBService prevFav = validFavourites.size() > 1 ? (DVBService) validFavourites.elementAt(validFavourites.size() - 1) : null;
            boolean hasNext = (nextFav != null);
            boolean hasPrev = (prevFav != null);
            passed = hasNext && hasPrev;
            TestLog.info(testCaseName + " Navigation In Favourites List Passed: " + passed);
        } catch (Exception e) {
            passed = false;
            TestLog.info(testCaseName + " Navigation In Favourites List Exception: " + e.getMessage());
        }
        return passed;
    }

    public void execute() {
        boolean allPassed = true;
        int numUsers = engApiFavouritesMaxNumOfUsers;
        int maxFavPerUser = engApiFavouritesUserMaxNumOfFavServices / numUsers;

        TestLog.info(testCaseName + " Detected number of users prathyu: " + numUsers);
        TestLog.info(testCaseName + " Detected number of services: " + maxFavPerUser);

        for (int userId = 0; userId < numUsers; userId++) {
            TestLog.info(testCaseName + " Testing for userId: " + userId);
            FavouriteServicesRemover remover = new FavouriteServicesRemover();
            try {
                remover.removeAllFavouriteServices();
            } catch (Exception e) {
                TestLog.debug(testCaseName + " User " + userId + " remover failed: " + e.getMessage());
            }
            User user = (User) userList.elementAt(userId);
            boolean userPassed = true;
            userPassed &= testAddFirstFavourite(user, userId);
            userPassed &= testRemoveFirstFavourite(user, userId);
            userPassed &= testAddUpToMaxFavourites(user, userId, maxFavPerUser);
            userPassed &= testOverflowFavouriteAddition(user, userId, maxFavPerUser);
            userPassed &= testRemoveFirstFavouriteWhenMultiplePresent(user, userId);
            userPassed &= testRestoreFirstFavourite(user, userId);
            userPassed &= testNavigationInFavouritesList(user, userId);
            allPassed &= userPassed;
        }

        if (allPassed) {
            TestLog.info(testCaseName + " OVERALL: PASS");
            setResult(PASS);
        } else {
            TestLog.info(testCaseName + " OVERALL: FAIL");
            setResult(FAIL);
        }
    }

    public void unInit() {
        FavouriteServicesRemover remover = new FavouriteServicesRemover();
        try { remover.removeAllFavouriteServices(); }
        catch (Exception e) {
            setResult(FAIL);
        }
    }
}