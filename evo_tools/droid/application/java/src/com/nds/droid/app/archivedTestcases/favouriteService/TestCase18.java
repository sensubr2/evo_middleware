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
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase18: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE_UNIQUE for non super user.
 *  Remove a service from list.
 *  Pass scenario: API remove(service) should throw InvalidFilterException.
 */
public class TestCase18 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

	TestLog.debug("Inside FavouriteServiceList TestCase18: init()");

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
	int userIndex = 0;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	UserManager userManager = UserManager.getInstance();
	User user = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBService service;
	boolean status = false;
	boolean test = false;

	TestLog.debug("Inside FavouriteServiceList TestCase18: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);

	    /* Get non user from the user list. */
	    list = userManager.getUserList();
	    user = (User) list.elementAt(userIndex);
	    /*
	     * Set favServiceFilter as LIST_TYPE_FAVOURITE and create favourite
	     * service list with a single service.
	     */
	    if (user != null) {
		TestLog.debug("Add a service  as favourite");
		favServiceFilter
			.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);
		favServiceList.SetFavouriteService(service);
				user.setFavouriteServiceList(favServiceList);
		user.commit();

		/*
		 * Set favServiceFilter as LIST_TYPE_FAVOURITE_UNIQUE. Remove a
		 * service using remove(Service service)
		 */
		favServiceFilter.setFilterType(favouriteListType);
		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);

		if (favServiceList.size() > 0) {
		    test = true;// this is set to know that exception is
		    		// occurring from right place
		    favServiceList.remove(service);
					user.setFavouriteServiceList(favServiceList);
		    user.commit();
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
	    TestLog.info("InvalidFilterException occured, test case passed");
	    if (test == true) {
		status = true;
	    }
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
	TestLog.debug("Inside FavouriteServiceList TestCase18: unInit()");
    }
}
