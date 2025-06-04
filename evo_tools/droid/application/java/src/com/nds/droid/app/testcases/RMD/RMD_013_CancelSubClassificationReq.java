/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  RMD/Droid
 *  Task/Module Name    :  RMD(Rich Meta Data)
 *  File Name           :  RMD_013_CancelSubClassificationReq.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

/**
 * Title: Perform metadata request to get Classification ID in response steps:
 * 1) create Metadata Request with parameters(request info and param bag) -
 * regionID,catalogID and software version 2) register Metadata RequestListener
 * - notified when response is available 3) send request with above
 * configurations 4)cancel the request immediately 5) check for Notification if
 * acquired fail the tset case
 */

public class RMD_013_CancelSubClassificationReq extends TestCase implements
		MetadataRequestListener {

	private String TC = " RMD_013_CancelSubClassificationReq ";

	private MetadataManager mdManager;
	private RequestInfo reqInfo1;
	private Hashtable reqTable1;
	private ParamBag reqParamBag1;
	private MetadataRequest metadataRequest;
	private boolean cancelRequest;
	private boolean mdRequestDestroy;
	private boolean mdResponseNotified = false;
	private boolean metadataExceptionOccured = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TC + "init start");
		mdManager = MetadataManager.getInstance();
		reqInfo1 = mdManager.createRequestInfo();
		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {
		TestLog.debug(TC + " execute start");
		cancelSubCLassificationReqImmedialtelyAfterSend();
		TestLog.debug(TC + " execute end");
	}

	public void unInit() {
		TestLog.debug(TC + "unInit start");

		try {
			if (metadataRequest != null) {
				TestLog.debug(TC + "unInit metadataRequest destroy called");
				metadataRequest.destroy();

			}
			if (metadataRequest != null) {
				TestLog.debug(TC + "unInit param bag destroy called");
				reqParamBag1.destroy();
			}
			mdManager = null;
			reqInfo1 = null;
			reqTable1 = null;
			mdRequestDestroy = true;
		} catch (MetadataException e) {
			TestLog.debug(TC + "unInit MetadataException for destroy !!!! "
					+ e.getMessage());
		}
		TestLog.debug(" ");
		TestLog.debug(TC + "Validation start");
		TestLog.debug(TC + "unInit cancelRequest: " + cancelRequest);
		TestLog.debug(TC + "unInit mdResponseNotified: " + mdResponseNotified);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "unInit metadataExceptionOccured: "
				+ metadataExceptionOccured);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * validation: 1) metadata request to send should be success 2)metadata
		 * and Parambag destroy should be success 3)response should not receive
		 * in notification 4)Any exception should not be thrown
		 * 
		 */
		if ((cancelRequest == true) && (mdRequestDestroy == true)) {
			if ((metadataExceptionOccured == false)
					&& (mdResponseNotified == false)) {
				setResult(PASS);
			}
			TestLog.debug(TC + "unInit test case PASSED ");
		} else {
			setResult(FAIL);
			TestLog.debug(TC + "unInit test case !!!! FAILED !!!!");
		}
		TestLog.debug(TC + "unInit end");
	}

	// will be called on metadataRequest.send() method
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		TestLog.debug(TC + "notifyMetadataResponse start");
		mdResponseNotified = true;
		TestLog.debug(TC + "notifyMetadataResponse end");

	}

	/* Used to send the metadata request for classification */
	private void cancelSubCLassificationReqImmedialtelyAfterSend() {
		TestLog.debug(TC + " sendAndCancelReq is called");
		int[] paramBag = new int[3];
		reqTable1 = new Hashtable();
		String catalogID = RMDSuite.catalogID;
		String regionID = RMDSuite.regionID;
		String language = RMDSuite.language;
		String classificationId = RMDSuite.classificationId;
		TestLog.debug(TC + " catalogID = " + catalogID);
		TestLog.debug(TC + " regionID = " + regionID);
		TestLog.debug(TC + " language = " + language);
		TestLog.debug(TC + " classificationId = " + classificationId);

		reqTable1.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				new String(classificationId));
		reqTable1.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(catalogID));
		reqTable1.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				RMDSuite.language));
		reqTable1.put(new Integer(MetadataFilterTypes.REGION_ID), new String(
				regionID));
		try {
			reqInfo1.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY,
					reqTable1);

			paramBag[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramBag[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			paramBag[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;

			reqParamBag1 = mdManager.createParamBag(paramBag);
			TestLog.debug(TC
					+ "cancelSubCLassificationReqImmedialtelyAfterSend createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo1,
					reqParamBag1);
			metadataRequest.registerMetadataRequestListener(this);

			TestLog.debug(TC
					+ "cancelSubCLassificationReqImmedialtelyAfterSend metadataRequest.send called");
			metadataRequest.send();
			// cancel the metadata request already sent
			metadataRequest.cancel();
			TestLog.debug(TC
					+ "cancelSubCLassificationReqImmedialtelyAfterSend metadataRequest.cancel called");

			cancelRequest = true;
			TestLog.debug("cancelSubCLassificationReqImmedialtelyAfterSend end");

		} catch (IllegalArgumentException e) {
			TestLog.debug(TC
					+ "cancelSubCLassificationReqImmedialtelyAfterSend IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			metadataExceptionOccured = true;
			TestLog.debug(TC
					+ "cancelSubCLassificationReqImmedialtelyAfterSend MetadataException !!!! "
					+ e.getMessage());
		}
	}
}
