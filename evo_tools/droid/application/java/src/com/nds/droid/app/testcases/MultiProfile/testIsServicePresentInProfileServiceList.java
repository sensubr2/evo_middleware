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

public class testIsServicePresentInProfileServiceList extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = true;
		TestLog.info("Inside testIsServicePresentInProfileServiceList: init()");
		return status;
	}

	public void execute() {
		boolean status = false;
		TestLog.info("Inside testIsServicePresentInProfileServiceList: execute()");
		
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
		if(fullServList.size()>4){
			status = true;
			service = fullServList.get(0);
			status  = profileServList.add(service);
			service = fullServList.get(1);
			status |= profileServList.add(service);
			service = fullServList.get(2);
			status |= profileServList.add(service);
			service = fullServList.get(3);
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
		
		if(status == true){
			service = fullServList.get(2);
			status = profileServList.contains(service);
			if(status == true){
				service = fullServList.get(4);
				status = profileServList.contains(service);
				if(status == false){
					setResult(PASS);
				} else{
					setResult(FAIL);
				}
			} else {
				setResult(FAIL);
			}
		} else {
			setResult(FAIL);
		}
		
		profileServList.destroy();
		fullServList.destroy();		
	}

	public void unInit() {
		TestLog.info("Inside testIsServicePresentInProfileServiceList: unInit()");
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
