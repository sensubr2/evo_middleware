package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.FavouriteServicesRemover;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.FavouriteServiceList;
import com.nds.epg.user.FavouriteServiceListFilter;
import com.nds.epg.user.InvalidFilterException;
import com.nds.epg.user.User;
import com.nds.epg.user.UserList;
import com.nds.epg.user.UserManager;

/* 
 *  TestCase32: Retrieve the favourite service list using the
 *  filter LIST_TYPE_FAVOURITE for any user.
 *  Remove all services from empty favourite service list.
 *  Pass scenario: API removeAll() should get  NoSuchElementException.
 */
public class TestCase32 extends TestCase {
    UserManager userManager = null;
    User user = null;
    UserList list = null;
    FavouriteServiceList favServiceList = null;
    FavouriteServiceListFilter favServiceFilter = null;
    int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_FAVOURITE;

    public boolean init(String sequenceId, TestCaseParam param) {
	boolean status = false;
	FavouriteServicesRemover removefevServices = new FavouriteServicesRemover();

	TestLog.debug("Inside FavouriteServiceList TestCase32: init()");
	userManager = UserManager.getInstance();
	favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	/* First remove all services from list*/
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
	boolean status = false;
	boolean test = true;

	TestLog.debug("Inside FavouriteServiceList TestCase32: execute()");

	try {
	    list = userManager.getUserList();
	    user = (User) list.elementAt(userIndex);

	    favServiceFilter.setFilterType(favouriteListType);
	    favServiceList = (FavouriteServiceList) user
		.getFavouriteServiceList(favServiceFilter);

	    /* Now from empty service list try to remove all services */
	    
	    if (favServiceList.size() == 0) {
		test = true;
		favServiceList.removeAll();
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
	    TestLog.info("ERR: NoSuchElementException occured, test case pass");
	    if (test == true) {
		status = true;
	    }
	} catch (InvalidFilterException e) {
	    TestLog.info("InvalidFilterException occured");
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    public void unInit() {
	TestLog.debug("Inside FavouriteServiceList TestCase32: unInit()");
	userManager = null;
	favServiceFilter = null;
    }
}
