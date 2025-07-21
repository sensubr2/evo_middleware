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

/* 
 *  TestCase1: Retrieve the super user favourite service list using the
 *  filter LIST_TYPE_ALL and set a service as favourite.
 *  Pass scenario: API SetFavouriteService(service) should succeed.
 */
public class TestCase1 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase1: init()");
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
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	int userIndex = 0;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	UserManager userManager = UserManager.getInstance();
	SuperUser superUser = null;
	User user = null;
	UserList list = null;
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBService service;
	boolean status = false;
	TestLog.debug("Inside FavouriteServiceList TestCase1: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);
	    /* Get the super user from the user list. */
	    superUser = userManager.getSuperUser();

	    /* Set the filter value */
	    favServiceFilter.setFilterType(favouriteListType);

	    list = userManager.getUserList();
	    if (list.size() != 0) {
		user = (User) list.elementAt(userIndex);
	    }

	    if (superUser != null) {

		favServiceList = (FavouriteServiceList) superUser
			.getAllFavouriteServiceList(favServiceFilter);

		/*
		 * Set the DVBService service as favourite service for super
		 * user.
		 */
		if (!userManager.isFavouriteChannel(superUser.getID(), service)) {
		    TestLog.debug("Setting as fav");
		    favServiceList.SetFavouriteService(service);
					superUser.setFavouriteServiceList(favServiceList);
		    superUser.commit();
		}
		/*
		 * If the service is favourite service for super user and 
		 * this service is not favourite service for other user 
		 * then set the status as true( to mark test case as pass).
		 */
		if ((userManager.isFavouriteChannel(superUser.getID(), service))
			&& (!userManager.isFavouriteChannel(user.getID(), service))) {
		    status = true;
		}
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
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
		FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
		try {
			removefevServices.removeAllFavouriteServices();
		} catch (IllegalStateException e) {
			TestLog.info("Err: IllegalStateException" + e.getMessage());
			setResult(FAIL);

		} catch (NoSuchElementException e) {
			TestLog.info("Err: NoSuchElementException" + e.getMessage());
			setResult(FAIL);

		} catch (PersistentStoreException e) {
			TestLog.info("Err: PersistentStoreException" + e.getMessage());
			setResult(FAIL);

		} catch (InvalidParameterException e) {
			TestLog.info("Err: InvalidParameterException" + e.getMessage());
			setResult(FAIL);

		} catch (InvalidFilterException e) {
			TestLog.info("Err: InvalidFilterException" + e.getMessage());
			setResult(FAIL);

		}
	TestLog.debug("Inside FavouriteServiceList TestCase1: unInit()");
    }

}
