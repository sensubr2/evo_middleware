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
 *  TestCase25: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE_UNIQUE for super user.
 *  Remove a service from list.
 *  Pass scenario: API remove(slot_num) should throw InvalidFilterException.
 */
public class TestCase25 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

	TestLog.debug("Inside FavouriteServiceList TestCase25: init()");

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
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE_UNIQUE;
	UserManager userManager = UserManager.getInstance();
	SuperUser superUser = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBService service;
	int slotNo = 0;
	boolean status = false;
	boolean test = false;
	TestLog.debug("Inside FavouriteServiceList TestCase25: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);

	    superUser = userManager.getSuperUser();
	    
	    /*
	     * Set favServiceFilter as LIST_TYPE_FAVOURITE and create favourite
	     * service list with a single service.
	     */
	    if (superUser != null) {
		favServiceFilter
			.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);
		favServiceList = (FavouriteServiceList) superUser
			.getAllFavouriteServiceList(favServiceFilter);
		favServiceList.SetFavouriteService(service);
				superUser.setFavouriteServiceList(favServiceList);
		superUser.commit();
	    }

	    /*
	     * Set favServiceFilter as LIST_TYPE_FAVOURITE_UNIQUE. Remove a
	     * service using remove(Service service)
	     */
	    if (superUser != null) {
		/* Set the filter value LIST_TYPE_FAVOURITE_UNIQUE */
		favServiceFilter.setFilterType(favouriteListType);
		favServiceList = (FavouriteServiceList) superUser
			.getAllFavouriteServiceList(favServiceFilter);

		if (favServiceList.size() > 0) {
		    test = true; // this is set to know that exception is
				 // occurring from right place
		    favServiceList.remove(slotNo);
					superUser.setFavouriteServiceList(favServiceList);
		    superUser.commit();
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
	TestLog.debug("Inside FavouriteServiceList TestCase25: unInit()");
    }
}
