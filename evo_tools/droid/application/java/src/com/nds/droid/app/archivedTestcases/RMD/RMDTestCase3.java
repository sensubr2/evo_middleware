package com.nds.droid.app.testcases.RMD;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;

// Testing the ParamBag creation with invalid integer parameters
public class RMDTestCase3 extends TestCase implements MetadataRequestListener {

	private ParamBag pb;
	private int[] params;
	private TestCaseParam tcp;
	private int invalidParameter = 1111;
	private MetadataManager manager;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside Init");
		tcp = param;
		/*invalidParameter = ParameterExtractor.getIntParamValue(tcp,
				"INVALID_VALUE");*/
		params = new int[3];
		params[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
		params[1] = invalidParameter; // Invalid Value..
		params[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
		TestLog.debug("Init Finished. return TRUE");
		return true;
	}

	public void execute() {
		TestLog.debug("Inside execute()");
		try {
			manager = MetadataManager.getInstance();
			pb = manager.createParamBag(params);
			TestLog.debug("Param Bag created Successfully. TestCase Failed.");
			setResult(FAIL);
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Pass.");
			setResult(PASS);
		}
		TestLog.debug("execute Ended.");
	}

	public void unInit() {
		params = null;
		pb = null;
		
		System.gc();
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		// TODO Auto-generated method stub
		
	}

}
