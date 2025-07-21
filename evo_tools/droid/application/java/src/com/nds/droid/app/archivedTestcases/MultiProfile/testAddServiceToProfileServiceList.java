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

public class testAddServiceToProfileServiceList extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = true;
		TestLog.info("Inside testAddServiceToProfileServiceList: init()");
		return status;
	}

	public void execute() {
		boolean status = true;
		TestLog.info("Inside testAddServiceToProfileServiceList: execute()");
		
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

		/* Add few services to Profile Service List */
		if(fullServList.size()>2){
			Object service;
			service = fullServList.get(1);
			if(profileServList.contains(service) == false) {
				status  = profileServList.add(service);				
			}
			service = fullServList.get(2);
			if( (profileServList.contains(service) == false) && (status == true) ) {
				status = profileServList.add(service);	
			}
			if(status == true) {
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
		}
		
		if (status == true) {
				status = profileServList.isEmpty();
				TestLog.info("AddedProfileServiceList isEmpty status"+status);
				if(status == false){
					if(profileServList.numberOfValidServices() == 2){
						TestLog.info("AddedProfileServiceList numberOfValidServices = 2; Testcase Passed");
						setResult(PASS);
					}else{
						TestLog.info("ERR: AddedProfileServiceList numberOfValidServices is not 2; Testcase Failed "+profileServList.numberOfValidServices());
						setResult(FAIL);
					}
				} else{
					TestLog.info("ERR: AddedProfileServiceList is empty; Testcase Failed");
					setResult(FAIL);
				}	
		} else {
			TestLog.info("ERR: Unable to add services and commit; Testcase Failed");
		    setResult(FAIL);
		}
		
		profileServList.destroy();
		fullServList.destroy();		
	}

	public void unInit() {
		TestLog.info("Inside testAddServiceToProfileServiceList: unInit()");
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
