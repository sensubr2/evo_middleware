/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   Rich Metadata
 *  File Name               :   RMDTestcase50.java
 *  Author                  :   Vijayra
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

// Validating the MetadataRequest.setRequestInfo() after getting the response for 
// the previous MetadataRequest.send() with valid parameters.
public class RMDTestCase20 extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;

	private RequestInfo requestInfo1;
	private RequestInfo requestInfo2;

	private Hashtable hashtable1;
	private Hashtable hashtable2;

	private MetadataRequest metadataRequest;

	private ParamBag paramBag;

	private String contentIdValue;

	private String contentInstanceIdValue;

	private String langValue;

	private int[] paramArr;

	private TestCaseParam tcp;

	private MetadataResponseEvent metadataResponse;

	private boolean gotResponse;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		TestLog.debug("[RMDTestcase20]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo1 = manager.createRequestInfo();
			hashtable1 = new Hashtable();
			contentIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");
			contentInstanceIdValue = ParameterExtractor.getStringParamValue(
					tcp, "CONTENT_INSTANCE_ID_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			
			
			hashtable1.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			hashtable1.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			hashtable1.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			hashtable1.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );

			requestInfo2 = manager.createRequestInfo();
			hashtable2 = new Hashtable();
			
			hashtable2.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
					new String("Movie/All"));
			
			hashtable2.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			
			
			hashtable2.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			
			hashtable2.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			hashtable2.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );

			paramArr = new int[3];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			paramBag = manager.createParamBag(paramArr);

			requestInfo1.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable1);
			requestInfo2.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable2);
			metadataRequest = manager.createMetadataRequest(requestInfo1,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);

			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ " LANGUAGE_VALUE " + langValue);

			metadataRequest.send();
			stall(RMDSuite.REQUEST_STALL_TIME);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e1) {
			TestLog.debug("MetadataException " + e1.getMessage());
		}
		return status;
	}

	public void execute() {

		TestLog.debug("[RMDTestcase20]Inside Execute");
		try {
			if (gotResponse == true) {
				metadataRequest.updateRequestInfo(requestInfo2);
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessageId());
			setResult(FAIL);
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;

		TestLog.debug("RMDTestcase20: notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
		metadataResponse = statusEvent;

		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			TestLog.debug("RMDTestcase20: notifyMetadataResponse(): status: "
					+ reqStatus.getStatus());
		}
		
		gotResponse = true;
		stall(0);
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase20]Inside unInit");
		try {
			if (metadataRequest != null)
				metadataRequest.destroy();
			if (metadataResponse != null)
				metadataResponse.destroy();

			manager = null;
			requestInfo1 = null;
			hashtable1 = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponse = null;
			
			System.gc();
		} catch (MetadataException e) {
			TestLog.debug("RMDTestcase20: uninit: MetadataException "
					+ e.getMessageId());
		}
	}
}
