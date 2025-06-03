package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase10: Retrive the super user favourite service list using the
 *  filter LIST_TYPE_FAVOURITE and set a service as favourite.
 *  Pass scenario: API SetFavouriteService(service, slotnumber) should
 *  throw InvalidFilterException.
 */
public class TestCase10 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase10: init()");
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
	int slotNum = 0;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	UserManager userManager = UserManager.getInstance();
	ServiceSelector serviceSelector = new ServiceSelector();
	SuperUser superUser = null;

	DVBService service2 = null;
	DVBService service1 = null;

	DVBServiceList serviceList = null;
	boolean status = false;
	TestLog.debug("Inside FavouriteServiceList TestCase10: execute()");

	try {
	    serviceList = (DVBServiceList) serviceSelector
		    .createServiceList(serviceMask);

	    if (serviceList.size() > 0) {
		service1 = (DVBService) serviceList.elementAt(0);
	    }
	    /* Get the super user from the user list. */
	    superUser = userManager.getSuperUser();

	    /* Set the filter value */
	    favServiceFilter.setFilterType(favouriteListType);

	    if (superUser != null) {

		favServiceList = (FavouriteServiceList) superUser
			.getAllFavouriteServiceList(favServiceFilter);
		
		/* Add a service to favourite service list, so that when
		 * next time test case ask for favourite list it should have
		 * at least one favourite service slot.
		 */
		if (service1 != null) {
		    TestLog.debug("Adding service1 as favourite");
		    favServiceList.SetFavouriteService(service1);
					superUser.setFavouriteServiceList(favServiceList);
		    superUser.commit();
		}

		favServiceList = (FavouriteServiceList) superUser
			.getAllFavouriteServiceList(favServiceFilter);

		if (serviceList.size() > 1) {
		    service2 = (DVBService) serviceList.elementAt(1);
		}
		/*
		 * Set the DVBService service2 as favourite service for super
		 * user at first slot.
		 */
		if (service2 != null) {
		    TestLog.debug("Adding service2 as favourite");
		    favServiceList.SetFavouriteService(service2, slotNum);
					superUser.setFavouriteServiceList(favServiceList);
		    superUser.commit();
		}

		if ((service1 == null) || (service2 == null)) {
		    TestLog.info("Insufficent services");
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
	    TestLog.info("ERR: InvalidServiceException occured");
	    e.printStackTrace();
	} catch (IndexOutOfBoundsException e) {
	    TestLog.debug("ERR: IndexOutOfBoundsException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	    e.printStackTrace();
	} catch (InvalidFilterException e) {
	    TestLog.info("InvalidFilterException occured: testcase PASS");
	    TestLog.info(e.getMessage());
	    status = true;
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase10: unInit()");
    }

}
