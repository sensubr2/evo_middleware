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

public class testRemoveServiceFromProfileServiceList extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside testRemoveServiceFromProfileServiceList: init()");
		return true;
	}

	public void execute() {
		boolean status = false;
		
		TestLog.debug("Inside testRemoveServiceFromProfileServiceList: execute()");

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
				
		/* Now remove one service from list */
		if (status == true) {
			service = fullServList.get(1);
			status  = profileServList.remove(service);
			if(status == true){
				try {
					PersistentStoreManager.getInstance().
						commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
				} catch (PersistentStoreException e) {
					TestLog.debug("ERR: commit PersistentStoreException");
					e.printStackTrace();
					status = false;
				} catch (InvalidParameterException e) {
					TestLog.debug("ERR: commit InvalidParameterException");
					e.printStackTrace();
					status = false;
				}
				if(profileServList.size() == 2){
					setResult(PASS);
				}else{
					setResult(FAIL);
				}
			} else{
				setResult(FAIL);
			}
		} else {
		    setResult(FAIL);
		}
		profileServList.destroy();
		fullServList.destroy();		
	}

	public void unInit() {
		TestLog.debug("Inside testRemoveServiceFromProfileServiceList: unInit()");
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
