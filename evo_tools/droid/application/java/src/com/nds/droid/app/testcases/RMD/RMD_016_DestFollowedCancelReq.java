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
 * Destroy the request followed by cance after send.
 * Steps: 1) Configure the request with catalogID,regionID,s/w version.
 * 2) register metadata request
 * 3)send the request with above configuration
 * 4)cancel immediately the request.
 * 5)Destroy the request followed by cancel immediately
 * 6)Response notification should not receive.
 * 7)If any exception not occured Pass the Test case else fail the test case  
 *    
 * 
 */
public class RMD_016_DestFollowedCancelReq extends TestCase implements
		MetadataRequestListener {

	private String TC = "RMD_016_DestFollowedCancelReq ";
	private MetadataManager mdManager;
	private RequestInfo reqInfo;
	private Hashtable reqTable;
	private ParamBag reqParamBag;
	private MetadataRequest metadataRequest;
	private boolean classificationReqSend;
	private boolean mdResponseNotified;
	private boolean metadataRequestDestroy;
	private boolean exceptionOccured = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TC + "init start");

		TestLog.debug(TC + " catalogID = " + RMDSuite.catalogID);
		TestLog.debug(TC + " regionID = " + RMDSuite.regionID);
		TestLog.debug(TC + " language = " + RMDSuite.language);
		mdManager = MetadataManager.getInstance();
		
		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {
		TestLog.debug(TC + " execute start");

		for (int index = 0; index < RMDSuite.maxTimeCancelPerform; index++) {
			TestLog.debug(TC + "exceptionOccured = " + exceptionOccured
					+ " at index = " + index);
			if (exceptionOccured == false) {
				createSendAndDestroyReq();
			}
		}

		TestLog.debug(TC + " execute end");
	}
/*
 * createSendAndDestroyReq method create request, send request and destroy request.
 * Initialize and destroy every thing same in this method because we are calling it multiple times
 */
	private void createSendAndDestroyReq() {
		TestLog.debug(TC + " createSendAndDestroyReq is called");
		int[] paramBag = new int[3];
		reqInfo = mdManager.createRequestInfo();
		reqTable = new Hashtable();

		reqTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(RMDSuite.catalogID));
		reqTable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				RMDSuite.language));
		reqTable.put(new Integer(MetadataFilterTypes.REGION_ID), new String(
				RMDSuite.catalogID));
		try {
			reqInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY,
					reqTable);
			paramBag[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramBag[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			paramBag[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;

			reqParamBag = mdManager.createParamBag(paramBag);
			TestLog.debug(TC
					+ "createSendAndDestroyReq createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo,
					reqParamBag);
			metadataRequest.registerMetadataRequestListener(this);

			TestLog.debug(TC
					+ "createSendAndDestroyReq metadataRequest.send called");
			metadataRequest.send();
			TestLog.debug(TC
					+ "createSendAndDestroyReq metadataRequest send completed");
			classificationReqSend = true;
			metadataRequest.cancel();
			TestLog.debug(TC
					+ "createSendAndDestroyReq metadataRequest cancel completed");
			metadataRequest.destroy();
			TestLog.debug(TC
					+ "createSendAndDestroyReq metadataRequest destroy completed");
			metadataRequestDestroy = true;
			metadataRequest = null;
			TestLog.debug(TC + " createSendAndDestroyReq end");
		} catch (IllegalArgumentException e) {
			exceptionOccured = true;
			TestLog.debug(TC
					+ "createSendAndDestroyReq IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			exceptionOccured = true;
			TestLog.debug(TC
					+ "sendAcreateSendAndDestroyReqndDestroyReq MetadataException !!!! "
					+ e.getMessageId());
		}
		try {
			if (metadataRequest != null) {
				TestLog.debug(TC + "sendAcreateSendAndDestroyReqndDestroyReq, metadataRequest.destroy called");
				metadataRequest.destroy();
				metadataRequest= null;
			}
			if (reqParamBag != null) {
				TestLog.debug(TC + "sendAcreateSendAndDestroyReqndDestroyReq, reqParamBag.destroy called");
				reqParamBag.destroy();
				reqParamBag = null;
			}
			reqInfo = null;
			reqTable = null;

		} catch (MetadataException e) {
			exceptionOccured = true;
			TestLog.debug(TC + "sendAcreateSendAndDestroyReqndDestroyReq, MetadataException for destroy !!!! "
					+ e.getMessageId());
		}
	}

	public void unInit() {
		TestLog.debug(TC + "unInit start");

		mdManager = null;
		TestLog.debug(" ");
		TestLog.debug(TC + "Validation start");
		TestLog.debug(TC + "unInit classificationReqSend: "
				+ classificationReqSend);
		TestLog.debug(TC + "unInit mdResponseNotified: " + mdResponseNotified);
		TestLog.debug(TC + "unInit metadataRequestDestroy: "
				+ metadataRequestDestroy);

		TestLog.debug(TC + "unInit exceptionOccured: " + exceptionOccured);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * check classification Request Send successfully. metadata response
		 * should not receive. metadata request cance and destroy should be successful.
		 * any exceptin should not throw.
		 * parambag destroy should be successful.
		 * 
		 */
		if ((classificationReqSend == true) && (mdResponseNotified == false)
				&& (metadataRequestDestroy == true)
				&& (exceptionOccured == false)) {
			setResult(PASS);
			TestLog.debug(TC + "unInit test case PASSED ");
		} else {
			setResult(FAIL);
			TestLog.debug(TC + "unInit test case !!!! FAILED !!!!");
		}
		TestLog.debug(TC + "unInit end");
	}
	
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		TestLog.debug(TC + " notifyMetadataResponse is called start ");
		mdResponseNotified = true;
		TestLog.debug(TC + " notificationReceived = " + mdResponseNotified);
		TestLog.debug(TC + " notifyMetadataResponse is called end ");
	}
}
