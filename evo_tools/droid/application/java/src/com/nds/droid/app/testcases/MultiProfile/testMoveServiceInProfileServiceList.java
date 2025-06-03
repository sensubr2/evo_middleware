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


public class testMoveServiceInProfileServiceList extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside testMoveServiceInProfileServiceList: init()");
		return true;
	}

	public void execute() {
		boolean status = true;

		TestLog.debug("Inside testMoveServiceInProfileServiceList: execute()");
		
		ServiceListHelper servListHelper = new ServiceListHelper();
		EPGServiceList profileServList = null;
		
		try {
			profileServList = servListHelper.getProfileServiceList(DVBService.USER_ID_2);
		} catch (IllegalArgumentException e1) {
			status = false;
			TestLog.info("ERR: getProfileServiceList - IllegalArgumentException");
			e1.printStackTrace();
		} catch (ObjectNotCreatedException e1) {
			status = false;
			TestLog.info("ERR: getProfileServiceList - ObjectNotCreatedException");
			e1.printStackTrace();
		}
		
		TestLog.info("status after profile list creation "+status);
		
		/* Get the full service list */
		EPGServiceList fullServList = null;
		try {
			fullServList = servListHelper.getServiceListWithAllServices();
		} catch (InvalidParameterException e) {
			status = false;
			TestLog.info("ERR: getServiceListWithAllServices InvalidParameterException");
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			status = false;
			TestLog.info("ERR: getServiceListWithAllServices ObjectNotCreatedException");
			e.printStackTrace();
		}

		TestLog.info("status after bat list creation "+status);
		
		Object service;
		/* Add few services to Profile Service List */
		if(fullServList.size()>5){
			service = fullServList.get(0);
			status  = profileServList.add(service);
			TestLog.info("status after add-0 "+status);
			service = fullServList.get(1);
			status  = (status) && (profileServList.add(service));
			TestLog.info("status after add-1 "+status);
			service = fullServList.get(2);
			status  = (status) && (profileServList.add(service));
			TestLog.info("status after add-2 "+status);
			service = fullServList.get(3);
			status  = (status) && (profileServList.add(service));
			TestLog.info("status after add-3 "+status);
			service = fullServList.get(4);
			status  = (status) && (profileServList.add(service));
			TestLog.info("status after add-5 "+status);
			service = fullServList.get(5);
			status  = (status) && (profileServList.add(service));
			TestLog.info("status after add-5 "+status);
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

		TestLog.info("status after all adds "+status);
		/* Make several Moves */
		status = (status) && (profileServList.move(1, 4));
		TestLog.info("status after move-1 "+status);
		status = (status) && (profileServList.move(5, 3));
		TestLog.info("status after move-2 "+status);
		status = (status) && (profileServList.move(2, 2));
		TestLog.info("status after move-3 "+status);
		
		if(status == true){
			try {
				PersistentStoreManager.getInstance().
				commit(EPGServiceList.LIST_CATEGORY_PROFILE_SERVICES);
			} catch (PersistentStoreException e) {
				status = false;
				e.printStackTrace();
			} catch (InvalidParameterException e) {
				status = false;
				e.printStackTrace();
			}
		}
		
		if (status == true) {
		    setResult(PASS);
		} else {
		    setResult(FAIL);
		}		

		profileServList.destroy();
		fullServList.destroy();
		
	}

	public void unInit() {
		TestLog.debug("Inside testMoveServiceInProfileServiceList: unInit()");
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
