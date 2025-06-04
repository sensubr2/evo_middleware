package com.nds.droid.app.testcases.MultiProfile;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.system.ClientProfile;

public class testRetrieveMaxProfileServices extends TestCase {
	
	private TestCaseParam testCaseParam	= null;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = true;
		TestLog.info("Inside testRetrieveMaxProfileServices: init()");
		this.testCaseParam = param;
		return status;
	}

	public void execute() {
		boolean status = false;
		TestLog.info("Inside testRetrieveMaxProfileServices: execute()");
		
		int maxProfileServices = 0;
		try {
			maxProfileServices = ClientProfile.getInstance().getClientMaxNumProfileServices(DVBService.USER_ID_2);
		} catch (IllegalArgumentException e) {
			TestLog.info("ERR: IllegalArgumentException occured");
			e.printStackTrace();
		}
		
		TestLog.info("Max Profile Services = "+maxProfileServices);
		
		int projMaxProfileServices = ParameterExtractor.getIntParamValue(testCaseParam, "EPGE_NV_MAX_NUM_PROFILE_SERVICES");
		
		TestLog.info("Proj Max Profile Services = "+projMaxProfileServices);
		
		if(maxProfileServices == projMaxProfileServices){
			status = true;
		}
		
		if(status == true) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.info("Inside testRetrieveMaxProfileServices: unInit()");	
	}

}
