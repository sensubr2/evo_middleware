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
 *  TestCase22: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for non super user.
 *  Remove a service from list.
 *  Pass scenario: API remove(service) should pass.
 */
public class TestCase22 extends TestCase {

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

	TestLog.debug("Inside FavouriteServiceList TestCase22: init()");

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
	int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;
	int userIndex = 0;
	DVBService service;
	UserManager userManager = UserManager.getInstance();
	User user1 = null;
	User user2 = null;
	UserList list = null;
	FavouriteServiceList favServiceList = null;
	FavouriteServiceListFilter favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	boolean status = false;
	
	TestLog.debug("Inside FavouriteServiceList TestCase22: execute()");

	try {
	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    service = (DVBService) SIManager.getInstance().getService(
		    serviceFilter);

	    list = userManager.getUserList();
	    user1 = (User) list.elementAt(userIndex);
	    
	    if (list.size() > 1) {
		user2 = (User) list.elementAt(userIndex + 1);
	    }
	    
	    /*
	     * Set favServiceFilter as LIST_TYPE_FAVOURITE and create favourite
	     * service list with a single service for user1.
	     */
	    favServiceFilter.setFilterType(favouriteListType);
	    
	    if (user1 != null) {
		TestLog.debug("Add a service as favourite to user1");
		favServiceList = (FavouriteServiceList) user1
			.getFavouriteServiceList(favServiceFilter);
		favServiceList.SetFavouriteService(service);
				user1.setFavouriteServiceList(favServiceList);
		user1.commit();
	    }

	     /* create favourite service list with a single service for user2.
	     */
	    if (user2 != null) {
		TestLog.debug("Add a service as favourite to user2");
		favServiceList = (FavouriteServiceList) user2
			.getFavouriteServiceList(favServiceFilter);
		favServiceList.SetFavouriteService(service);
				user2.setFavouriteServiceList(favServiceList);
		user2.commit();
	    }
	    
	    /*
	     * Remove a service using remove(Service service)
	     */
	    if (user1 != null) {
		/* Set the filter value */
		favServiceList = (FavouriteServiceList) user1
			.getFavouriteServiceList(favServiceFilter);
		TestLog.debug("Remove favourite service from user1 favourite service list");
		if (favServiceList.size() > 0) {
		    favServiceList.remove(service);
					user1.setFavouriteServiceList(favServiceList);
		    user1.commit();
		}
	    }

	    /*
	     * If the service is not favourite service for user1 and it is still
	     * favourite service for user2, mark the status as true. If projects
	     * only one user then, if the service is not favourite service for 
	     * user1 mark the status as true. 
	     */
	    if (!userManager.isFavouriteChannel(user1.getID(), service)) {
		TestLog.debug("Service is not a favourite service for user1");
		if (user2 != null) {
		    if (userManager.isFavouriteChannel(user2.getID(), service)) {
			status = true;
		    }
		} else {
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
	    TestLog.info("InvalidFilterException occured");
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase22: unInit()");
    }
}
