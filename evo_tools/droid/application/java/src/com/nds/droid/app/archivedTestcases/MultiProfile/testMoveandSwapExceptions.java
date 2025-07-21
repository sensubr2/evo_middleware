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

public class testMoveandSwapExceptions extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside testMoveandSwapExceptions: init()");
		return true;
	}

	public void execute() {
		TestLog.info("Inside testMoveandSwapExceptions: unInit()");
		boolean status = false;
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
		if(fullServList.size()>5){
			service = fullServList.get(0);
			status  = profileServList.add(service);
			service = fullServList.get(1);
			status  = (status) && (profileServList.add(service));
			service = fullServList.get(2);
			status  = (status) && (profileServList.add(service));
			service = fullServList.get(3);
			status  = (status) && (profileServList.add(service));
			service = fullServList.get(4);
			status  = (status) && (profileServList.add(service));
			service = fullServList.get(5);
			status  = (status) && (profileServList.add(service));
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
		
		boolean test_result = false;
		
		if(status == true) {
			try {
				status  = profileServList.move(1, 15);
			} catch (IndexOutOfBoundsException e) {
				TestLog.info("As Expected - IndexOutOfBoundsException occured from_index");
				test_result = true;
			}
			if(test_result == true) {
				test_result = false;
				try {
					status  = profileServList.move(17, 3);
				} catch (IndexOutOfBoundsException e) {
					TestLog.info("As Expected - IndexOutOfBoundsException occured to_index");
					test_result = true;
				}
			}
			if(test_result == true) {
				test_result = false;
				try {
					status  = profileServList.move(18, 13);
				} catch (IndexOutOfBoundsException e) {
					TestLog.info("As Expected - IndexOutOfBoundsException occured from_index and to_index");
					test_result = true;
				}
			}
			if(test_result == true) {
				test_result = false;
				try {
					status  = profileServList.swap(1, 15);
				} catch (IndexOutOfBoundsException e) {
					TestLog.info("As Expected - IndexOutOfBoundsException occured index1");
					test_result = true;
				}
			}
			if(test_result == true) {
				test_result = false;
				try {
					status  = profileServList.swap(17, 3);
				} catch (IndexOutOfBoundsException e) {
					TestLog.info("As Expected - IndexOutOfBoundsException occured index2");
					test_result = true;
				}
			}
			if(test_result == true) {
				test_result = false;
				try {
					status  = profileServList.swap(18, 13);
				} catch (IndexOutOfBoundsException e) {
					TestLog.info("As Expected - IndexOutOfBoundsException occured index1 and index2");
					test_result = true;
				}
			}
			if(test_result == true) {
				setResult(PASS);
			} else {
				TestLog.info("ERR: Move and Swap Exception tests FAIL");
			}
		} else {
			TestLog.info("ERR: FAIL before move and swap tests");
			setResult(FAIL);
		}
		
		profileServList.destroy();
		fullServList.destroy();
	}

	public void unInit() {
		TestLog.info("Inside testMoveandSwapExceptions: unInit()");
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
