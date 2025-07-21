package com.nds.droid.app.testcases.MultiProfile;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.UserManager;

public class testRefreshProfileServiceListExceptions extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside testRefreshProfileServiceListExceptions: init()");
		return true;
	}

	public void execute() {
		boolean status = false;
		TestLog.info("Inside testRefreshProfileServiceListExceptions: execute()");
		
		UserManager userManager = UserManager.getInstance();
		
		byte refreshMode = 2; /* Illegal value */
		int  sourceType  = DVBServiceFilter.PROFILE_SERVICE;
		try {
			userManager.refreshServiceList(refreshMode, sourceType);
		} catch (IllegalArgumentException e) {
			status = true;
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			e.printStackTrace();
		}

		if(status == true){
			status = false;
			refreshMode = UserManager.LIST_REFRESH_ON_BAT_UPDATE;
			sourceType  = 1; /* Illegal value */
			try {
				userManager.refreshServiceList(refreshMode, sourceType);
			} catch (IllegalArgumentException e) {
				status = true;
				e.printStackTrace();
			} catch (PersistentStoreException e) {
				e.printStackTrace();
			}			
		}
		
		if(status == true){
			status = false;
			refreshMode = UserManager.LIST_REFRESH_ON_BAT_UPDATE;
			sourceType  = 4; /* Illegal value */
			try {
				userManager.refreshServiceList(refreshMode, sourceType);
			} catch (IllegalArgumentException e) {
				status = true;
				e.printStackTrace();
			} catch (PersistentStoreException e) {
				e.printStackTrace();
			}			
		}
		
		if (status == true) {
		    setResult(PASS);
		} else {
		    setResult(FAIL);
		}					
	}

	public void unInit() {
		TestLog.info("Inside testRefreshProfileServiceListExceptions: unInit()");
		ServiceListHelper servListHelper = new ServiceListHelper();
		try {
			servListHelper.removeAllProfileServices();
		} catch (InvalidParameterException e) {
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			e.printStackTrace();
		}		
	}

}
