package com.nds.droid.app.testcases.MultiProfile;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

public class testProfileServiceListRollback extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside testProfileServiceListRollback: init()");
		return true;
	}

	public void execute() {
		boolean status = false;
		
		TestLog.info("Inside testProfileServiceListRollback: execute()");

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

		Object service;
		/* Add few services to Profile Service List */
		if(fullServList.size()>2){
			service = fullServList.get(0);
			status  = profileServList.add(service);
			service = fullServList.get(1);
			status |= profileServList.add(service);
			service = fullServList.get(2);
			status |= profileServList.add(service);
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
		}
		profileServList.destroy();
				
		/* Now remove one service and check */
		if (status == true) {
			service = fullServList.get(0);
			try {
				profileServList = servListHelper.getProfileServiceList(DVBService.USER_ID_2);
			} catch (IllegalArgumentException e1) {
				TestLog.info("ERR: getProfileServiceList - IllegalArgumentException");
				e1.printStackTrace();
			} catch (ObjectNotCreatedException e1) {
				TestLog.info("ERR: getProfileServiceList - ObjectNotCreatedException");
				e1.printStackTrace();
			}			
			status  = profileServList.remove(service);
			if(status == true){
				try {
					PersistentStoreManager.getInstance().
						rollback(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
				} catch (PersistentStoreException e) {
					TestLog.info("ERR: rollback PersistentStoreException");
					e.printStackTrace();
					status = false;
				} catch (InvalidParameterException e) {
					TestLog.info("ERR: rollback InvalidParameterException");
					e.printStackTrace();
					status = false;
				}
				profileServList.destroy();
				
				try {
					profileServList = servListHelper.getProfileServiceList(DVBService.USER_ID_2);
				} catch (IllegalArgumentException e1) {
					TestLog.info("ERR: getProfileServiceList - IllegalArgumentException");
					e1.printStackTrace();
				} catch (ObjectNotCreatedException e1) {
					TestLog.info("ERR: getProfileServiceList - ObjectNotCreatedException");
					e1.printStackTrace();
				}
				
				if(profileServList.size() == 3){
					TestLog.info("Rollback Testcase Pass");
					setResult(PASS);
				}else{
					TestLog.info("Rollback Testcase Fail - size is not 3 .. It is "+profileServList.size());
					TestLog.info("Num Valid Service = "+profileServList.numberOfValidServices());
					setResult(FAIL);
				}
			} else{
				TestLog.info("Remove service failed");
				setResult(FAIL);
			}
		} else {
			TestLog.info("Add service failed");
		    setResult(FAIL);
		}
		
		profileServList.destroy();
		fullServList.destroy();		
	}

	public void unInit() {
		TestLog.info("Inside testProfileServiceListRollback: unInit()");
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
