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
 *  
 *  TestCase4: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for non super user and set a service as favourite.
 *  Pass scenario: API SetFavouriteService(service) should succeed.
 */
public class TestCase4 extends TestCase {
     
    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase4: init()");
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
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	int userIndex = 0;
	UserManager userManager = UserManager.getInstance();
	User user1 = null;
	User user2 = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();

	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	DVBService service;
	
	boolean status = false;
	TestLog.debug("Inside FavouriteServiceList TestCase4: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);

	    /* Set the filter value LIST_TYPE_ALL */
	    favServiceFilter.setFilterType(favouriteListType);
	 
	    /* Get non user from the user list. */
	    list = userManager.getUserList();
	    user1 = (User) list.elementAt(userIndex);
	    
	    TestLog.debug("The number of favourite user are: "+list.size());
	    
	    if (list.size() > 1) {
		user2 = (User) list.elementAt(userIndex+1);
	    }

	    if (user1 != null) {

		favServiceList = (FavouriteServiceList) user1
			.getFavouriteServiceList(favServiceFilter);

		if (!userManager.isFavouriteChannel(user1.getID(), service)) {
		    TestLog.debug("Setting as fav");
		    favServiceList.SetFavouriteService(service);
					user1.setFavouriteServiceList(favServiceList);
		    user1.commit();
		}
		
		/*
		 * If the service is a favourite service for user1 and 
		 * it is not favourite for any other user mark the test
		 * case as pass.
		 */
		if (userManager.isFavouriteChannel(user1.getID(), service)) {
		    if (user2 != null) {
			if (!userManager.isFavouriteChannel(user2.getID(), service)){
			    status = true;
			}
		    } else {
			 status = true;
		    }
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
		TestLog.debug("Inside FavouriteServiceList TestCase4: unInit()");
    }

}
