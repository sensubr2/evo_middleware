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
 *  File Name           :  RMD_012_CancelClassificationReq.java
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
 * Title: Cancel the request to get Classification ID. steps: 1)create Metadata
 * Request with parameters(request info and param bag) - regionID,catalogID and
 * software version. 2) register Metadata RequestListener - notified when
 * response is available. 3)Cancel the metadata request without sending so
 * metadata exception should occured 4)If exception occur pass the test case
 * else fail the test case
 * 
 */

public class RMD_012_WthoutSendingReqCancleIt extends TestCase implements
		MetadataRequestListener {

	private String TC = " RMD_012_WthoutSendingReqCancleIt ";
	private MetadataManager mdManager;
	private RequestInfo reqInfo;
	private Hashtable reqTable;
	private ParamBag reqParamBag;
	private MetadataRequest metadataRequest;
	private boolean cancelClassificationReq = false;
	private boolean mdRequestDestroy = false;
	private boolean notificationRecieved = false;
	private boolean mdExceptionInCancelReq = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(TC + "init start");
		mdManager = MetadataManager.getInstance();
		reqInfo = mdManager.createRequestInfo();
		TestLog.debug(TC + " catalogID = " + RMDSuite.catalogID);
		TestLog.debug(TC + " regionID = " + RMDSuite.regionID);
		TestLog.debug(TC + " language = " + RMDSuite.language);
		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {

		TestLog.debug(TC + " execute start");
		cancelCLassificationReqWithoutSend();
		TestLog.debug(TC + " execute end");
	}

	public void unInit() {

		TestLog.debug(TC + "unInit start");
		try {
			if (metadataRequest != null) {
				TestLog.debug(TC + "unInit metadataRequest destroy called");
				metadataRequest.destroy();
			}
			if (reqParamBag != null) {
				TestLog.debug(TC + "unInit parambag destroy called");
				reqParamBag.destroy();
			}
			metadataRequest = null;
			reqParamBag = null;
			mdManager = null;
			reqInfo = null;
			reqTable = null;
			mdRequestDestroy = true;
		} catch (MetadataException e) {
			TestLog.debug(TC + "unInit MetadataException for destroy !!!! "
					+ e.getMessage());
		}
		TestLog.debug(" ");
		TestLog.debug(TC + "Validation start");
		TestLog.debug(TC + "unInit cancelClassificationReq: "
				+ cancelClassificationReq);
		TestLog.debug(TC + "unInit notificationRecieved: "
				+ notificationRecieved);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "unInit mdExceptionInCancelReq: " + mdExceptionInCancelReq);

		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * validation: 1) metadat cancel should throw exception 2)metadata
		 * request and param bag destroy successful 3)metadata exceptionm should
		 * occur 4)Notification should not receive anyhow(from previous request
		 * may be then we will check previous test case)
		 * 
		 */
		if ((cancelClassificationReq == false)
				&& (notificationRecieved == false)
				&& (mdRequestDestroy == true) && (mdExceptionInCancelReq == true)) {
			setResult(PASS);
			TestLog.debug(TC + "unInit test case PASSED ");
		} else {
			setResult(FAIL);
			TestLog.debug(TC + "unInit test case !!!! FAILED !!!!");
		}
		TestLog.debug(TC + "unInit end");
	}

	// will be notified on metadataRequest.send() method
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		TestLog.debug(TC + "notifyMetadataResponse start");
		notificationRecieved = true;
		TestLog.debug(TC + "notifyMetadataResponse end");
	}

	/* Used to send the metadata request for classification */
	private void cancelCLassificationReqWithoutSend() { 
		TestLog.debug(TC + " cancelCLassificationReqWithoutSend is called");
		int[] paramBag = new int[3];
		reqTable = new Hashtable();

		reqTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(RMDSuite.catalogID));
		reqTable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				RMDSuite.language));
		reqTable.put(new Integer(MetadataFilterTypes.REGION_ID), new String(
				RMDSuite.regionID));

		try {
			reqInfo.setRequestData(RequestInfo.CLASSIFICATION_DETAIL, reqTable);

			paramBag[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramBag[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			paramBag[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;

			reqParamBag = mdManager.createParamBag(paramBag);
			TestLog.debug(TC
					+ "cancelCLassificationReqWithoutSend, createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo,
					reqParamBag);
			metadataRequest.registerMetadataRequestListener(this);

			// cancel the metadata request without send
			metadataRequest.cancel();
			TestLog.debug(TC
					+ "cancelCLassificationReqWithoutSend, metadataRequest cancel successful ");

			cancelClassificationReq = true;
			TestLog.debug(TC + "cancelCLassificationReqWithoutSend end");

		} catch (IllegalArgumentException e) {
			TestLog.debug(TC
					+ "cancelCLassificationReqWithoutSend, IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			// IF any query(send or cancel) fails this exception will occur
			mdExceptionInCancelReq = true;
			TestLog.debug(TC
					+ "cancelCLassificationReqWithoutSend, MetadataException !!!! "
					+ e.getMessageId());
		}
	}
}
