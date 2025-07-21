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
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.SuperUser;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase31: Retrieve the favourite service list using the
 *  filter LIST_TYPE_ALL for super user.
 *  Remove all services from list for super user.
 *  Pass scenario: API removeAll() should remove all services only for super user and user service list is not impacted.
 */
public class TestCase31 extends TestCase {
    UserManager userManager = null;
    SuperUser superUser = null;
    User user = null;
    UserList list = null;
    FavouriteServiceListFilter favServiceFilter = null;
    int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;
    boolean status = false;

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside FavouriteServiceList TestCase31: init()");
	
	boolean retValue = false;
	
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	TestLog.debug("Inside FavouriteServiceList TestCase31: init()");
	try {
		retValue = removefevServices.removeAllFavouriteServices();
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
	
	userManager = UserManager.getInstance();
	favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	
	return retValue;
    }

    public void execute() {
	int userIndex = 1;
	DVBServiceFilter serviceFilter = (DVBServiceFilter) DVBServiceFilter
		.getDVBServiceFilter();
	int serviceMask = DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK;
	DVBService service1 = null;
	DVBService service2 = null;
	ServiceList serviceList = null;
	FavouriteServiceList superUserFavServiceList = null;
	FavouriteServiceList userFavServiceList = null;

	TestLog.debug("Inside FavouriteServiceList TestCase31: execute()");

	try {
	    superUser = userManager.getSuperUser();
	    list = userManager.getUserList();

	    if (list.size() > 1) { // If Multiusers are available 
		user = (User) list.elementAt(userIndex);
	    }

	    serviceFilter.setDVBServiceTypeMask(serviceMask);
	    serviceList = SIManager.getInstance().getServiceList(serviceFilter);
	    if (serviceList.size() >= 2) {
		service1 = (DVBService) serviceList.next();
		service2 = (DVBService) serviceList.next();

		/*
		 * Add one service to superuser list
		 */
		favServiceFilter
			.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

		if (superUser != null) {
		    superUserFavServiceList = (FavouriteServiceList) superUser
			    .getAllFavouriteServiceList(favServiceFilter);
		    superUserFavServiceList.SetFavouriteService(service1);
					superUser.setFavouriteServiceList(superUserFavServiceList);
		    superUser.commit();
		}

		/*
		 * Add one service to non superuser list, if multiuser is
		 * supported
		 */
		if (user != null) {
		    userFavServiceList = (FavouriteServiceList) user
			    .getFavouriteServiceList(favServiceFilter);
		    userFavServiceList.SetFavouriteService(service2);
					user.setFavouriteServiceList(userFavServiceList);
		    user.commit();
		}

		/* remove all services from list */
		favServiceFilter.setFilterType(favouriteListType);

		superUserFavServiceList = (FavouriteServiceList) superUser
			.getAllFavouriteServiceList(favServiceFilter);/* get all favourite service list */

		TestLog.debug("superuser Favourite list size for LIST_TYPE_ALL" + superUserFavServiceList.size());
		if (superUserFavServiceList.size() > 0) {
		    superUserFavServiceList.removeAll();
					superUser.setFavouriteServiceList(superUserFavServiceList);
		    superUser.commit();
		}

		favServiceFilter
			.setFilterType(FavouriteServiceListFilter.LIST_TYPE_FAVOURITE);

		superUserFavServiceList = (FavouriteServiceList) superUser
			.getFavouriteServiceList(favServiceFilter);
		TestLog.debug("superuser Favourite list size for LIST_TYPE_FAVOURITE " + superUserFavServiceList.size());
		/*
		 * If favourite service list size for super and non super user
		 * is zero mark test cases as pass
		 */
		if (superUserFavServiceList.size() == 0) {
		    if (user != null) {
			userFavServiceList = (FavouriteServiceList) user
				.getFavouriteServiceList(favServiceFilter);
			if (userFavServiceList.size() == 0) {
			    status = true;
			}
		    } else {
			status = true;
		    }
		}
	    } else {
		TestLog.info("Insufficent services");
		status = true;
	    }
	} catch (PersistentStoreException e) {
	    TestLog.debug("ERR: PersistentStoreException occured");
	    e.printStackTrace();
	} catch (InvalidParameterException e) {
	    TestLog.debug("ERR: InvalidParameterException occured");
	    e.printStackTrace();
	} catch (IndexOutOfBoundsException e) {
	    TestLog.debug("ERR: IndexOutOfBoundsException occured");
	    e.printStackTrace();
	} catch (NoSuchElementException e) {
	    TestLog.debug("ERR: NoSuchElementException occured");
	} catch (InvalidFilterException e) {
	    TestLog.info("InvalidFilterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceFilterException e) {
	    TestLog.debug("ERR: InvalidServiceFilterException occured");
	    e.printStackTrace();
	} catch (InvalidServiceException e) {
	    TestLog.debug("ERR: InvalidServiceException occured");
	    e.printStackTrace();
	}

    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase31: unInit()");
	
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();
	
	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
	
	try {
	    removefevServices.removeAllFavouriteServices();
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
	
	userManager = null;
	favServiceFilter = null;
    }
}
