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
 *  File Name           :  RMD_014_CancelSubClasificationReqAfterCanceldReq.java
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
 * 
 * Title: cancel metadata request which is already cancelled, to get
 * SubClassification ID steps: 1) create Metadata Request with
 * parameters(request info and param bag) - regionID,catalogID,classificationId
 * and software version 2) register Metadata RequestListener - notified when
 * response is available 3) send request with above configurations 4) cancel the
 * metadata request 5)Again cancel the same metadata request 6) check for
 * metadata exception. 7)check for response notification 8) If metadata
 * exception occur and notification didn't received PAss the test case else Fail
 * the test case
 * 
 */

public class RMD_014_CancleRequestTwiceBeforeResponse extends TestCase
		implements MetadataRequestListener {/* BB: CancleRequestTwiceBeforeResponse()---done */

	private String TC = " RMD_014_CancelAlreadyCanceldSubClassificationReq ";

	private MetadataManager mdManager;
	private RequestInfo reqInfo;
	private Hashtable reqTable;
	private ParamBag reqParamBag;
	private MetadataRequest metadataRequest;
	private boolean firstCancelReq = false;
	private boolean secondCancelReq = false;
	private boolean mdRequestDestroy = false;
	private boolean notificationRecieved = false;
	private boolean metadataExceptionOccured = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(TC + "init start");

		TestLog.debug(TC + " catalogID = " + RMDSuite.catalogID);
		TestLog.debug(TC + " regionID = " + RMDSuite.regionID);
		TestLog.debug(TC + " language = " + RMDSuite.language);
		TestLog.debug(TC + " classificationId = " + RMDSuite.classificationId);

		mdManager = MetadataManager.getInstance();
		reqInfo = mdManager.createRequestInfo();
		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {

		TestLog.debug(TC + " execute start");
		cancelAlreadyCancelledReq();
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
				TestLog.debug(TC + "unInit reqParamBag destroy called");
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
		TestLog.debug(TC + "unInit firstCancelReq: "
				+ firstCancelReq);
		TestLog.debug(TC + "unInit secondCancelReq: "
				+ secondCancelReq);
		TestLog.debug(TC + "unInit notificationRecieved: "
				+ notificationRecieved);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "unInit metadataExceptionOccured: "
				+ metadataExceptionOccured);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * validation: 1) metadata request to send and cancel should be successful.
		 * 2) cancel request second time should not be successful.
		 * 3)notification should received
		 * 4)metadata exception should receive.
		 * 5)metadata request and parambag destroy should be successful.
		 * 
		 */
		if ((firstCancelReq == true)&&(secondCancelReq == false) && (notificationRecieved == false)
				&& (mdRequestDestroy == true)
				&& (metadataExceptionOccured == true)) {
			setResult(PASS);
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
		notificationRecieved = true;
		TestLog.debug(TC + "notifyMetadataResponse end");
	}

	/* Used to send the metadata request for subclasification */
	private void cancelAlreadyCancelledReq() {/* BB: change ----done*/

		TestLog.debug(TC + " cancelAlreadyCancelledReq is called");
		int[] paramBag = new int[3];
		reqTable = new Hashtable();

		reqTable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				new String(RMDSuite.classificationId));
		reqTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(RMDSuite.catalogID));
		reqTable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				RMDSuite.language));
		reqTable.put(new Integer(MetadataFilterTypes.REGION_ID), new String(
				RMDSuite.regionID));
		try {
			reqInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY,
					reqTable);

			paramBag[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramBag[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			paramBag[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;

			reqParamBag = mdManager.createParamBag(paramBag);
			TestLog.debug(TC
					+ "cancelAlreadyCancelledReq, createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo,
					reqParamBag);
			metadataRequest.registerMetadataRequestListener(this);

			TestLog.debug(TC
					+ "cancelAlreadyCancelledReq, metadataRequest send called");
			metadataRequest.send();

			// cancel the metadata request already sent
			metadataRequest.cancel();
			firstCancelReq = true;/* BB: update variable names  -- done*/
			TestLog.debug(TC
					+ "cancelAlreadyCancelledReq, metadataRequest cancel called and cancelRequestStatus1 = "+firstCancelReq);
			metadataRequest.cancel();
			TestLog.debug(TC
					+ "cancelAlreadyCancelledReq, metadataRequest cancel called second time");
			secondCancelReq = true; /* BB: update variable names --done */
			TestLog.debug(TC+"cancelAlreadyCancelledReq end");

		} catch (IllegalArgumentException e) {
			TestLog.debug(TC
					+ "cancelAlreadyCancelledReq IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			metadataExceptionOccured = true;
			TestLog.debug(TC
					+ "cancelAlreadyCancelledReq MetadataException !!!! "
					+ e.getMessage());
		}
	}
}
