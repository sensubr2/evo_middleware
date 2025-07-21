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
import com.nds.epg.user.UserManager;

/* 
 *  TestCase5: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for superuser.Insert a duplicate entry.
 *  Pass scenario: API SetFavouriteService(service) should succeed and there is should not be 
 *  repeated entry.
 */
public class TestCase5 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase5: init()");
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
	UserManager userManager = UserManager.getInstance();
	SuperUser user = null;
	FavouriteServiceList favServiceList = null;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	int listSize = -1;
	FavouriteServiceListFilter favServiceFilter = null;
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	DVBService service;
	boolean status = false;
	TestLog.debug("Inside FavouriteServiceList TestCase5: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);
	    /* Get the filter object */
	    favServiceFilter = FavouriteServiceListFilter
		    .getFavouriteServiceListFilter();
	    /* Set the filter value LIST_TYPE_ALL */
	    favServiceFilter.setFilterType(favouriteListType);

	    /* Get non user from the user list. */
	    user = userManager.getSuperUser(); // super user

			if (user != null) {

				favServiceList = (FavouriteServiceList) user
						.getAllFavouriteServiceList(favServiceFilter);
				if (!userManager.isFavouriteChannel(user.getID(), service)) {
					TestLog.debug("Setting as fav");
					favServiceList.SetFavouriteService(service);
					user.setFavouriteServiceList(favServiceList);
					user.commit();

					favServiceList = (FavouriteServiceList) user
							.getAllFavouriteServiceList(favServiceFilter);
					listSize = favServiceList.size();

					/* Insert duplicate entry */
					favServiceList.SetFavouriteService(service);
					user.setFavouriteServiceList(favServiceList);
					user.commit();

				}

		favServiceList = (FavouriteServiceList) user
			.getAllFavouriteServiceList(favServiceFilter);
		/*
		 * If the favourite list size remains same after insertion of
		 * duplicate entry, mark the status as true.
		 */
		if (favServiceList.size() == listSize) {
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
	    TestLog.info("ERR: InvalidFilterException occured");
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
	TestLog.debug("Inside FavouriteServiceList TestCase5: unInit()");
    }

}
