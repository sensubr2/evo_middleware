package com.nds.droid.app.testcases.RMD;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.ParamBag;

// Testing the ParamBag creation with valid integer parameters
public class RMDTestCase2 extends TestCase {

	private ParamBag pb;
	private int[] params;
	private MetadataManager manager;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside Init");
		params = new int[3];
		params[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
		params[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
		params[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
		TestLog.debug("Init Finished. return TRUE");
		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute()");
		try {
			manager = MetadataManager.getInstance();
			pb = manager.createParamBag(params);
			TestLog.debug("Param Bag created Successfully. TestCase Pass.");
			setResult(PASS);
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase fails.");
			setResult(FAIL);
		}
		TestLog.debug("execute Ended.");
	}

	public void unInit() {
		params = null;
		pb = null;
		
		System.gc();
	}
}
