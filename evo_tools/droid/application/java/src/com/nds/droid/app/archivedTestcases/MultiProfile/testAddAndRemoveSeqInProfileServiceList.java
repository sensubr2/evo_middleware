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

public class testAddAndRemoveSeqInProfileServiceList extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = true;
		TestLog.info("Inside testAddAndRemoveSeqInProfileServiceList: init()");
		return status;
	}

	public void execute() {
		boolean status = false;
		TestLog.info("Inside testAddAndRemoveSeqInProfileServiceList: execute()");
		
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

		/* Add few services to Profile Service List and commit */
		if(fullServList.size()>5){
			Object service;
			service = fullServList.get(1);
			status  = profileServList.add(service);
			service = fullServList.get(2);
			status |= profileServList.add(service);
			service = fullServList.get(3);
			status |= profileServList.add(service);
			service = fullServList.get(4);
			status |= profileServList.add(service);
			service = fullServList.get(5);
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
				
		/* Remove two services and commit */
		if(status == true){
			Object service;
			service = fullServList.get(2);
			status |= profileServList.remove(service);
			service = fullServList.get(4);
			status |= profileServList.remove(service);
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
		
		/* Again add the removed services and check the order */
		if(status == true){
			Object service;
			service = fullServList.get(4);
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
		
		if(status == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		
		profileServList.destroy();
		fullServList.destroy();
	}

	public void unInit() {
		TestLog.info("Inside testAddAndRemoveSeqInProfileServiceList: unInit()");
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
