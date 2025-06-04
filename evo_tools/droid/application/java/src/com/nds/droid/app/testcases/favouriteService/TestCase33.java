package com.nds.droid.app.testcases.favouriteService;

import java.util.NoSuchElementException;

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
 *  TestCase33: Retrieve the favourite service list using the
 *  filter LIST_TYPE_ALL for any user.
 *  Remove all services from favourite service list.
 *  Pass scenario: API removeAll() should throw InvalidFilterException.
 */
public class TestCase33 extends TestCase {
    UserManager userManager = null;
    User user = null;
    UserList list = null;
    FavouriteServiceList favServiceList = null;
    FavouriteServiceListFilter favServiceFilter = null;
    int favouriteListType = FavouriteServiceListFilter.LIST_TYPE_ALL;

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside FavouriteServiceList TestCase33: init()");
	userManager = UserManager.getInstance();
	favServiceFilter = FavouriteServiceListFilter
		.getFavouriteServiceListFilter();
	return true;
    }

    public void execute() {
	int userIndex = 0;
	boolean status = false;
	boolean test = true;

	TestLog.debug("Inside FavouriteServiceList TestCase33: execute()");

	try {
	    list = userManager.getUserList();
	    user = (User) list.elementAt(userIndex);

	    favServiceFilter.setFilterType(favouriteListType);
	    favServiceList = (FavouriteServiceList) user
		.getFavouriteServiceList(favServiceFilter);

	    favServiceList.removeAll();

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
	    e.printStackTrace();
	} catch (InvalidFilterException e) {
	    TestLog.info("InvalidFilterException occured, testCase passed");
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
	TestLog.debug("Inside FavouriteServiceList TestCase33: unInit()");
	userManager = null;
	favServiceFilter = null;
    }
}
