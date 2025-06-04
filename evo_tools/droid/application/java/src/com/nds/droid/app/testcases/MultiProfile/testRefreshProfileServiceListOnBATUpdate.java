package com.nds.droid.app.testcases.MultiProfile;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.user.UserManager;

/* 
	This testcase is not fully automatic. Following manual intervention is needed to completely test refresh on BAT update functionality
	After all testcases are executed, 
		1. Remove one service from BAT list
		2. Comment out add part in testcase below 
		3. Add PrintProfileServiceList after entry and after exit in RefreshProfileServiceListOnBATUpdate in profile.c
		4. Rebuild and rerun this testcase 
		5. Expected result - Print at entry should print the removed services but print at exit should not print the removed service.
*/
public class testRefreshProfileServiceListOnBATUpdate extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = true;
		TestLog.info("Inside testRefreshProfileServiceListOnBATUpdate: init()");
		return status;
	}

	public void execute() {
		boolean status = false;
		TestLog.info("Inside testRefreshProfileServiceListOnBATUpdate: execute()");
		
		ServiceListHelper servListHelper = new ServiceListHelper();
		EPGServiceList profileServList = null;
		
		try {
			profileServList = servListHelper.getProfileServiceList(DVBService.USER_ID_2);
		} catch (IllegalArgumentException e1) {
			TestLog.info("ERR: getProfileServiceList - IllegalArgumentException");
			e1.printStackTrace();
		} catch (ObjectNotCreatedException e1) {
			TestLog.info("ERR: getProfileServiceList - ObjectNotCreatedException");
			e1.printStackTrace();
		}
		
		/* Get the full service list */
		EPGServiceList fullServList = null;
		try {
			fullServList = servListHelper.getServiceListWithAllServices();
		} catch (InvalidParameterException e) {
			TestLog.info("ERR: getServiceListWithAllServices InvalidParameterException");
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ERR: getServiceListWithAllServices ObjectNotCreatedException");
			e.printStackTrace();
		}
		
		int listSize = fullServList.size();
		TestLog.info("List Obtained - List Size = "+listSize);

		DVBService service;
		/* Add few services to Profile Service List */
		for(int servCount = 1; servCount < 6; servCount++){
			status = true;
			service = (DVBService)fullServList.get(servCount);
			try {
				TestLog.info("Actual channel Number -> "+service.getActualChannelNumber()+"    ServiceChannelNumber -> "+service.getServiceChannelNumber()+"    Service Name -> "+service.getServiceName());
			} catch (InvalidServiceException e) {
				status = false;
				e.printStackTrace();
			}
			
			if(false == profileServList.contains((Object)service)) {
				profileServList.add((Object)service);				
			}
		}
		
		try {
			PersistentStoreManager.getInstance().
				commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
		} catch (PersistentStoreException e) {
			TestLog.info("ERR: commit PersistentStoreException");
			e.printStackTrace();
			status = false;
		} catch (InvalidParameterException e) {
			TestLog.info("ERR: commit InvalidParameterException");
			e.printStackTrace();
			status = false;
		}		
		
		try {
			UserManager.getInstance().refreshServiceList(UserManager.LIST_REFRESH_ON_BAT_UPDATE, DVBServiceFilter.PROFILE_SERVICE);
		} catch (IllegalArgumentException e) {
			status = false;
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			status = false;
			e.printStackTrace();
		}
			
		if(status == true){			
			setResult(PASS);			
		} else {
			setResult(FAIL);
		}
		
		profileServList.destroy();
		fullServList.destroy();
	}

	public void unInit() {
		TestLog.info("Inside testRefreshProfileServiceListOnBATUpdate: unInit()");
		ServiceListHelper servListHelper = new ServiceListHelper();
		try {
			servListHelper.removeAllProfileServices();
		} catch (InvalidParameterException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}		
	}

}
