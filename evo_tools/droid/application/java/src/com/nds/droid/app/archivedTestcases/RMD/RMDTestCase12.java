package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

// Validating the RequestInfo interface with non-null hashtable but valid filter type and invalid filter data
// and valid request type params.
public class RMDTestCase12 extends TestCase {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable filterTable;
	int reqType = RequestInfo.CONTENT_DETAIL;
	private int[] paramArr;
	private ParamBag paramBag;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		try {
			TestLog.debug("Inside Init");
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			filterTable = new Hashtable();
			filterTable.put(new Integer(MetadataFilterTypes.LOCATOR), new Integer(
					100));

			paramArr = new int[6];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS;
			paramArr[3] = MetadataPropertyType.PROPERTY_MEDIA_LIST;
			paramArr[4] = MetadataPropertyType.PROPERTY_GENRE_LIST;
			paramArr[5] = MetadataPropertyType.PROPERTY_WEBKEY_LIST;
			paramBag = manager.createParamBag(paramArr);

			TestLog.debug("RMDTestCase12: requestType: " + reqType
					+ "filterTable: " + filterTable + "Size: "
					+ filterTable.size());
			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("RMDTestCase12: Exception requestType: " + reqType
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
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(PASS);
		}
	}

	public void unInit() {
		manager = null;
		requestInfo = null;
		paramBag = null;
		
		System.gc();
		TestLog.debug("Inside unInit");
	}
}
