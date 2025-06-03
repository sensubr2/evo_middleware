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
 *  File Name           :  RMD_011_CancelReqAfterResRecieved.java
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

/*
 * Test to perform cancel request after response received
 * steps:- 1) make a request for catalog ID with regionId and SW version.
 * 2)Register meta data request listener
 * 2) send the request and wait for response to receive.
 * 3)After response receive cancel the metadata request
 * 4) If Meta data Exception occur Pass The test cases else Fail the test case
 * 
 */
public class RMD_011_CancelReqAfterResRecieved extends TestCase implements
		MetadataRequestListener {

	private String TC = " RMD_011_CancelReqAfterResRecieved ";
	private MetadataManager mdManager = null;
	private RequestInfo reqInfo = null;
	private Hashtable reqTable = null;
	private ParamBag reqParamBag = null;
	private MetadataRequest metadataRequest = null;
	private boolean mdRequestDestroy = false;
	private boolean mdRequestSend = false;
	private boolean mdResponseNotfied = false;
	private boolean mdCancleExcepAftrResponse = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(TC + "init start");
		// read regionID & swVersion from droid.cfg file

		TestLog.debug(TC + "init regionID: " + RMDSuite.regionID);
		TestLog.debug(TC + "init swVersion: " + RMDSuite.swVersion);
		mdManager = MetadataManager.getInstance();
		reqInfo = mdManager.createRequestInfo();
		reqTable = new Hashtable();
		// configure the params to get catalogue ID
		reqTable.put(new Integer(MetadataFilterTypes.REGION_ID), new String(
				RMDSuite.regionID));
		reqTable.put(new Integer(MetadataFilterTypes.VERSION), new String(
				RMDSuite.swVersion));

		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {

		TestLog.debug(TC + "execute start");
		int[] paramBag = new int[1];
		try {
			reqInfo.setRequestData(reqInfo.CATALOGUE_ID, reqTable);
			paramBag[0] = MetadataPropertyType.PROPERTY_CATALOGUE_ID;
			reqParamBag = mdManager.createParamBag(paramBag);
			// create metadata request for request info param set and send the
			// request
			TestLog.debug(TC + "execute createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo,
					reqParamBag);
			metadataRequest.registerMetadataRequestListener(this);
			TestLog.debug(TC + "execute metadataRequest.send called");
			metadataRequest.send();
			stall(RMDSuite.WAIT_TIME_3_SEC);
			mdRequestSend = true;
			TestLog.debug(TC + "execute end");
		} catch (IllegalArgumentException e) {
			TestLog.debug(TC + "execute IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.debug(TC + "execute MetadataException !!!! "
					+ e.getMessageId());
		}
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

			mdManager = null;
			metadataRequest = null;
			reqInfo = null;
			reqTable = null;
			reqParamBag = null;
			mdRequestDestroy = true;
		} catch (MetadataException e) {
			TestLog.debug(TC + "unInit MetadataException for destroy !!!! "
					+ e.getMessageId());
		}
		TestLog.debug(" ");
		TestLog.debug(TC + "Validation start");
		TestLog.debug(TC + "unInit mdRequestSend: " + mdRequestSend);
		TestLog.debug(TC + "unInit mdResponseNotfied: " + mdResponseNotfied);
		TestLog.debug(TC + "unInit mdCancleExcepAftrResponse: "
				+ mdCancleExcepAftrResponse);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/*
		 * 1)metadata RequestSend should be successful 2) Metadata response
		 * notification should receive. 3) Metadata cancel request should throww
		 * exception(Metadata Exception) 4) Metadata Request destroy should
		 * successful 5) Parambag destroy should successful If all is true pass
		 * the test case
		 */
		if ((mdRequestSend == true) && (mdResponseNotfied == true)
				&& (mdRequestDestroy == true)
				&& (mdCancleExcepAftrResponse == true)) {
			setResult(PASS);
			TestLog.debug(TC + "unInit test case PASSED ");
		} else {
			setResult(FAIL);
			TestLog.debug(TC + "unInit test case !!!! FAILED !!!!");
		}
		TestLog.debug(TC + "unInit end");
	}

	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		TestLog.debug(TC + "notifyMetadataResponse start");
		mdResponseNotfied = true;
		try {
			TestLog.debug(TC
					+ "notifyMetadataResponse metadataRequest cancel called after notification received");
			metadataRequest.cancel();
		} catch (MetadataException e) {
			mdCancleExcepAftrResponse = true;
			TestLog.debug(TC + "notifyMetadataResponse MetadataException !!!! "
					+ e.getMessageId());
		}
		TestLog.debug(TC + "notifyMetadataResponse end");
	}

}
