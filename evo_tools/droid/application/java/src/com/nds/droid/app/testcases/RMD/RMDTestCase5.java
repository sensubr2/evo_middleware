package com.nds.droid.app.testcases.RMD;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;

// Testing the ParamBag creation with invalid string parameters
public class RMDTestCase5 extends TestCase implements MetadataRequestListener {

	private ParamBag pb;
	private String[] params;
	private TestCaseParam tcp;
	private String title = new String("content:title");
	private String contentId  = null;
	private String eventId = new String("content:event_id");
	private MetadataManager manager;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside Init");
		params = new String[3];
		tcp = param;
		/*title = ParameterExtractor.getStringParamValue(tcp, "CONTENT_TITLE");
		eventId = ParameterExtractor.getStringParamValue(tcp,
				"CONTENT_EVENT_ID");*/
		params[0] = title;
		params[1] = contentId;
		params[2] = eventId;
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
