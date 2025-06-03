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
 *  TestCase16: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE_UNIQUE for non super user and set a service as favourite.
 *  Pass scenario: API SetFavouriteService(service, slot) should throw InvalidFilterException.
 */
public class TestCase16 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

	TestLog.debug("Inside FavouriteServiceList TestCase16: init()");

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
	int slotNo = 0;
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
	
	TestLog.debug("Inside FavouriteServiceList TestCase16: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);

	    /* Get non user from the user list. */
	    list = userManager.getUserList();
	    user = (User) list.elementAt(userIndex);

	    /*
	     * Set favServiceFilter as LIST_TYPE_FAVOURITE and create favourite
	     * service list.
	     */
	    if (user != null) {
		favServiceFilter
			.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);
		favServiceList.SetFavouriteService(service);
				user.setFavouriteServiceList(favServiceList);
		user.commit();
	    }

	    /*
	     * Set favServiceFilter as LIST_TYPE_FAVOURITE_UNIQUE. Add a service
	     * to favourite service list using SetFavouriteService(service,
	     * slotNo).
	     */
	    if (user != null) {
		/* Set the filter value LIST_TYPE_FAVOURITE_UNIQUE */
		favServiceFilter.setFilterType(favouriteListType);

		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);

		test = true; // this is used to make sure that exception is
		// occurred at write place
		favServiceList.SetFavouriteService(service, slotNo);
				user.setFavouriteServiceList(favServiceList);
		user.commit();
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
	TestLog.debug("Inside FavouriteServiceList TestCase16: unInit()");
    }

}
