package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.RequestInfo;

// Validating the RequestInfo interface with valid hashtable and request type params.
public class RMDTestCase9 extends TestCase {

	private MetadataManager manager;

	private RequestInfo requestInfo;

	private Hashtable filterTable;

	private int reqType;
	private String contentId;
	private String instanceId;
	private String lang;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		try {
			TestLog.debug("Inside Init");
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			filterTable = new Hashtable();
			contentId = ParameterExtractor.getStringParamValue(tcp,
				"CONTENT_ID_VALUE");
			instanceId = ParameterExtractor.getStringParamValue(
					tcp, "CONTENT_INSTANCE_ID_VALUE");
			lang = ParameterExtractor.getStringParamValue(tcp,
				"LANGUAGE_VALUE");
			
			reqType = ParameterExtractor.getIntParamValue(tcp, "REQUEST_TYPE_VALUE");
			
			filterTable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			filterTable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(lang));

			TestLog.debug("RMDTestCase9: requestType: " + reqType
					+ "filterTable: " + filterTable + "Size: "
					+ filterTable.size());
			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("RMDTestCase9: Exception requestType: " + reqType
					+ "filterTable: " + filterTable);
			TestLog.debug("Got IllegalArgumentException. Testcase Fail.");
			e1.printStackTrace();
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Fail.");
			e.printStackTrace();
		}
		return status;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		try {
			requestInfo.setRequestData(reqType, filterTable);
			setResult(PASS);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException thrown while setting the parameters with setRequestData() method");
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug("Inside unInit");
		requestInfo = null;
	}
}
