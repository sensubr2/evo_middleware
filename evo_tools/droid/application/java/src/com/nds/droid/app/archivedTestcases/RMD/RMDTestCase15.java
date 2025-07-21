package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

// Validating the MetadataManager.createMetadataRequest() with non-null but invalid parameter objects.
public class RMDTestCase15 extends TestCase {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private ParamBag pb;
	int reqType = RequestInfo.CONTENT_DETAIL;
	private Hashtable filterTable;
	private int[] params;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;

		try {
			TestLog.debug("Inside Init");
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();

			filterTable = new Hashtable();
		/*	filterTable.put(new Integer(MetadataFilterTypes.CONTENT_ID),
					new String("32456"));*/
			filterTable.put(
					new Integer(100),
					new String("34"));
			filterTable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			filterTable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String("eng"));
			filterTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			filterTable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );

			params = new int[3];
			params[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			params[1] = 100;
			params[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;

			status = true;
		} catch (IllegalArgumentException e1) {
			TestLog.debug("Got IllegalArgumentException. Testcase Pass.");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Got Exception. Testcase Fail.");
		}
		return status;
	}

	public void execute() {

		TestLog.debug("Inside Execute");
		try {
			pb = manager.createParamBag(params);
			manager.createMetadataRequest(requestInfo, pb);
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(PASS);
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessage());
			setResult(PASS);
		}
	}

	public void unInit() {
		manager = null;
		requestInfo = null;
		pb = null;
		
		TestLog.debug("Inside unInit");
	}
}
