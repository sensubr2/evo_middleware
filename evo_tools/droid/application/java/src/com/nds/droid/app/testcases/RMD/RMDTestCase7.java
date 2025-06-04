package com.nds.droid.app.testcases.RMD;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.ParamBag;

// Testing the ParamBag creation with invalid String parameters and valid integer params.
public class RMDTestCase7 extends TestCase {

	private ParamBag pb;
	private String[] strParams;
	private int[] intParams;
	private MetadataManager manager;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside Init");
		strParams = new String[3];
		strParams[0] = new String("content:title");
		strParams[1] = null;
		strParams[2] = new String("content:event_id");
		
		intParams = new int[3];
		intParams[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
		intParams[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST; 
		intParams[2] = MetadataPropertyType.PROPERTY_AWARD_INFO_LIST;
		
		TestLog.debug("Init Finished. return TRUE");
		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute()");
		try {
			manager = MetadataManager.getInstance();
			pb = manager.createParamBag(intParams, strParams);
			TestLog.debug("Param Bag created Successfully. TestCase Failed.");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Pass.");
			setResult(PASS);
		}
		TestLog.debug("execute Ended.");
	}

	public void unInit() {
		strParams = null;
		intParams = null;
		pb = null;
		
		System.gc();
	}
}
