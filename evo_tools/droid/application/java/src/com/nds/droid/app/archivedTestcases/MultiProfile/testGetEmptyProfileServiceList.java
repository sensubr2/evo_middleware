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

public class testGetEmptyProfileServiceList extends TestCase {

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Inside testGetEmptyProfileServiceList: init()");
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
		return true;
	}

	public void execute() {
		TestLog.info("Inside testGetEmptyProfileServiceList: execute()");
		boolean status = true;
		ServiceListHelper servListHelper = new ServiceListHelper();
		EPGServiceList profServList = null;
		try {
			profServList = servListHelper.getProfileServiceList(DVBService.USER_ID_2);
		} catch (IllegalArgumentException e) {
			TestLog.info("ERR: getProfileServiceList IllegalArgumentException");
			e.printStackTrace();
			status = false;
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ERR: getProfileServiceList ObjectNotCreatedException");
			e.printStackTrace();
			status = false;
		}
		
		if(status == true){
			status = profServList.isEmpty();
			if (status == true) {
			    setResult(PASS);
			} else {
			    setResult(FAIL);
			}
			profServList.destroy();
		}
		else{
			setResult(FAIL);
		}
		
	}

	public void unInit() {
		TestLog.info("Inside testGetEmptyProfileServiceList: unInit()");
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
