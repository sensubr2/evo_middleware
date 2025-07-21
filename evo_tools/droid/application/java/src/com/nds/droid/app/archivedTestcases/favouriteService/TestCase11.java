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
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase11: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for non super user and set a service as favourite.
 *  Pass scenario: API SetFavouriteService(service, slotNum) should 
 *  throw InvalidFilterException.
 */
public class TestCase11 extends TestCase {
    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase11: init()");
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
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	UserManager userManager = UserManager.getInstance();
	User user = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter.getFavouriteServiceListFilter();
	ServiceSelector serviceSelector = new ServiceSelector();
	DVBService service2 = null;
	DVBService service1 = null;
	boolean status = false;
	DVBServiceList serviceList = null;
	int slotNum = 0;
	TestLog.debug("Inside FavouriteServiceList TestCase11: execute()");

	try {
	    serviceList = (DVBServiceList) serviceSelector
		.createServiceList(serviceMask);

	    if (serviceList.size() > 0) {
		    service1 = (DVBService) serviceList.elementAt(0);
	    }
	    /* Set the filter value LIST_TYPE_ALL */
	    favServiceFilter.setFilterType(favouriteListType);
	 
	    /* Get non user from the user list. */
	    list = userManager.getUserList();
	    user = (User) list.elementAt(userIndex);

	    if (user != null) {

		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);
		
		/* Add a service to favourite service list, so that when
		 * next time test case ask for favourite list it should have
		 * at least one favourite service slot.
		 */
		if (service1 != null) {
		    TestLog.debug("Adding service1 as favourite");
		    favServiceList.SetFavouriteService(service1);
					user.setFavouriteServiceList(favServiceList);
		    user.commit();
		}

		favServiceList = (FavouriteServiceList) user
			.getFavouriteServiceList(favServiceFilter);
		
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
					user.setFavouriteServiceList(favServiceList);
		    user.commit();  
		}
		
		if (service1 == null || service2 == null){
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
	    TestLog.debug("ERR: InvalidServiceException occured");
	    e.printStackTrace();
	} catch (IndexOutOfBoundsException e) {
	    TestLog.debug("ERR: IndexOutOfBoundsException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	    e.printStackTrace();
	} catch (InvalidFilterException e) {
	    TestLog.info("InvalidFilterException occured: tescase PASS");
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
	TestLog.debug("Inside FavouriteServiceList TestCase11: unInit()");
    }

}
