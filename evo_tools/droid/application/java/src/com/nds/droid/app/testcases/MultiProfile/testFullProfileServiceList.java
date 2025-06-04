package com.nds.droid.app.testcases.MultiProfile;

import com.nds.core.ObjectNotCreatedException;
/* import com.nds.droid.app.helper.ParameterExtractor; */
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;

public class testFullProfileServiceList extends TestCase {
	
	/* private TestCaseParam tcp = null; */

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside testFullProfileServiceList: init()");
		/* tcp = param; */
		return true;
	}

	public void execute() {
		boolean status = false;
		ServiceListHelper servListHelper = new ServiceListHelper();
		
		TestLog.info("Inside testFullProfileServiceList: execute()");
		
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

		EPGServiceList profileServList = null;
		/* Get Profile Service List */
		try {
			profileServList = servListHelper.getProfileServiceList(DVBService.USER_ID_2);
		} catch (IllegalArgumentException e) {
			TestLog.info("ERR: getProfileServiceList IllegalArgumentException");
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ERR: getProfileServiceList ObjectNotCreatedException");
			e.printStackTrace();
		}
				
		/* Add maximum possible services to Profile Service List */
		int maxProfileServices = 10; /* ParameterExtractor.getIntParamValue(tcp, "EPGE_NV_MAX_NUM_PROFILE_SERVICES"); */
		int counter = 0;
		Object service;
		if(fullServList.size() > maxProfileServices){
			for(counter = 0; counter < maxProfileServices; counter++){
				service = fullServList.get(counter);
				status  = profileServList.add(service);
				if(status == false){
					break;
				}
			}
			
			/* Now adding an extra serice to Profile Service List */
			if(status == true){
				TestLog.info("Maximum possible services added at this stage");
				try {
					PersistentStoreManager.getInstance().commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
				} catch (PersistentStoreException e) {
					TestLog.info("commit PersistentStoreException");
					e.printStackTrace();
				} catch (InvalidParameterException e) {
					TestLog.info("commit InvalidParameterException");
					e.printStackTrace();
				}
				service = fullServList.get(counter);
				status  = profileServList.add(service);
				
				if (status == false) {
				    setResult(PASS);
				} else {
				    setResult(FAIL);
				}					
			}
			else{
				setResult(FAIL);
			}			
		}
		else{
			TestLog.info("ERR: This case cannot be tested");
		}
		profileServList.destroy();
		fullServList.destroy();
	}

	public void unInit() {
		TestLog.info("Inside testFullProfileServiceList: unInit()");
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
