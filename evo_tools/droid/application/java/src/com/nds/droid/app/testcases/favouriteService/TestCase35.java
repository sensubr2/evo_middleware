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
import com.nds.epg.user.UserException;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 * Note: Run this test cases only if the project support multi favourite users!!!.
 * 
 *  TestCase35: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for super user.
 *  Assign a service from super user favourite service list to non super user 
 *  Pass scenario: API assignToUser(int userID) should assign the service to user.
 */
public class TestCase35 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

	TestLog.debug("Inside FavouriteServiceList TestCase35: init()");

	try {
	    status = removefevServices.removeAllFavouriteServices();
	} catch (IllegalStateException e) {
	    TestLog.debug("ERR: IllegalStateException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	    e.printStackTrace();
	} catch (PersistentStoreException e) {
	    TestLog.debug("ERR: PersistentStoreException occured");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("ERR: InvalidParameterException occured");
	    e.printStackTrace();
	} catch (InvalidFilterException e) {
	    TestLog.debug("ERR: InvalidFilterException occured");
	    e.printStackTrace();
	}

	return status;
    }

    public void execute() {

	int userIndex = 1;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	UserManager userManager = UserManager.getInstance();
	SuperUser superUser = null;
	User user = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBService service;
	boolean status = false;
	TestLog.debug("Inside FavouriteServiceList TestCase35: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);

	    superUser = userManager.getSuperUser();
	    
	    list = userManager.getUserList();

	    if (list.size() >= 2) {
		user = (User) list.elementAt(userIndex);
		/*
		 * Set favServiceFilter as LIST_TYPE_FAVOURITE and create
		 * favourite service list with a single service.
		 * Assign this service to user2.
		 */
		if (superUser != null) {
		    TestLog.debug("Add a service as favourite to superUser");
		    favServiceFilter.setFilterType(favouriteListType);
		    favServiceList = (FavouriteServiceList) superUser
			    .getFavouriteServiceList(favServiceFilter);
		    favServiceList.SetFavouriteService(service);
		    superUser.commit();
		    favServiceList = (FavouriteServiceList) superUser
			    .getFavouriteServiceList(favServiceFilter);
		    TestLog.debug("Assign a service to other user");
		    favServiceList.setCurrentIndex(0);
		    favServiceList.assignToUser(user.getID());
		    superUser.commit();
		}
		
		if (userManager.isFavouriteChannel(user.getID(), service)){
		    status = true;
		} 

	    } else {
		TestLog.info("Mulit user support is not available, marking " +
				"the test case as pass");
		status = true;
	    }
	} catch (PersistentStoreException e) {
	    TestLog.debug("ERR: PersistentStoreException occured");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("ERR: InvalidParameterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("ERR: InvalidServiceFilterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceException e) {
	    TestLog.debug("ERR: InvalidServiceException occured");
	    e.printStackTrace();
	} catch (IndexOutOfBoundsException e) {
	    TestLog.debug("ERR: IndexOutOfBoundsException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	    e.printStackTrace();
	} catch (InvalidFilterException e) {
	    TestLog.debug("ERR: InvalidFilterException occured");
	} catch (UserException e) {
	    TestLog.debug("ERR: UserException occured");
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase35: unInit()");
    }
}
