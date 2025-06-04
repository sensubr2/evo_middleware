package com.nds.droid.app.testcases.RMD;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.ParamBag;

// Testing the ParamBag creation with valid String parameters and valid integer params.
public class RMDTestCase8 extends TestCase {

	private ParamBag pb;
	private String[] strParams;
	private int[] intParams;
	private TestCaseParam tcp;
	private String title = new String("content:title");
	private String contentId  = new String("content:content_id");
	private String eventId = new String("content:event_id");
	private MetadataManager manager;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside Init");
		tcp = param;
		/*title = ParameterExtractor.getStringParamValue(tcp, "CONTENT_TITLE");
		contentId = ParameterExtractor.getStringParamValue(tcp, "CONTENT_ID");
		eventId = ParameterExtractor.getStringParamValue(tcp,
				"CONTENT_EVENT_ID");*/
		strParams = new String[3];
		strParams[0] = title;
		strParams[1] = contentId;
		strParams[2] = eventId;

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
			TestLog.debug("Param Bag created Successfully. TestCase Passed.");
			setResult(PASS);
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Failed.");
			setResult(FAIL);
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
