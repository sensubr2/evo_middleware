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
 *  File Name           :  RMD_005_ClassificationReqWithInvalidReqType.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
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

/**
 * Title: Perform metadata request to get SUBClassification ID in response
 * steps: 1) create Metadata Request with parameters
 * regionID,catalogID,classificationId and software version with Invalid Request
 * type2) register Metadata RequestListener - notified when response is
 * available 3) send request with above configurations 4) check for
 * classification ID in response notification 5) If classification Id is got
 * Fail the test case 6) if metadata exception is got Pass the test case
 */

public class RMD_005_ClassificationReqWithInvalidReqType extends TestCase
		implements MetadataRequestListener {

	private String TC = " RMD_005_ClassificationReqWithInvalidReqType ";
	private MetadataManager mdManager;
	private RequestInfo reqInfo1;
	private Hashtable reqTable1;
	private ParamBag reqParamBag1;
	private MetadataRequest metadataRequest;
	private boolean mdRequestSend;
	private boolean mdResponseNotified;
	private boolean mdRequestDestroy;
	private boolean classificationAcquired = false;
	private int baseClassificationType = 0;
	private Classification baseClassification = null;
	private boolean exceptionOccured = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(TC + "init start");
		mdManager = MetadataManager.getInstance();
		reqInfo1 = mdManager.createRequestInfo();
		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {
		TestLog.debug(TC + " execute start");
		sendReqForClassificationID();
		TestLog.debug(TC + " execute end");
	}

	public void unInit() {
		TestLog.debug(TC + "unInit start");
		try {
			if (metadataRequest != null) {
				TestLog.debug(TC + "unInit metadataRequest.destroy called");
				metadataRequest.destroy();
			}
			mdManager = null;
			reqInfo1 = null;
			reqTable1 = null;
			reqParamBag1 = null;
			mdRequestDestroy = true;
		} catch (MetadataException e) {
			TestLog.debug(TC + "unInit MetadataException for destroy !!!! "
					+ e.getMessage());
		}
		TestLog.debug(" ");
		TestLog.debug(TC + "Validation start");
		TestLog.debug(TC + "unInit exceptionOccured: " + exceptionOccured);
		TestLog.debug(TC + "unInit mdRequestSend: " + mdRequestSend);
		TestLog.debug(TC + "unInit mdResponseNotified: " + mdResponseNotified);
		TestLog.debug(TC + "unInit classificationAcquired: "
				+ classificationAcquired);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * validation: 1) metadata request to send should be success fully 2)
		 * metadata response should be notified 3) classificationID should be
		 * not available in response 4) Metadata xception should occur 5)
		 * metadata destroy should be success
		 */
		if ((mdRequestSend == true) && (mdResponseNotified == true)
				&& (mdRequestDestroy == true) && (exceptionOccured == true)
				&& (classificationAcquired == false)) {
			setResult(PASS);
			TestLog.debug(TC + "unInit test case PASSED ");
		} else {
			setResult(FAIL);
			TestLog.debug(TC + "unInit test case !!!! FAILED !!!!");
		}
		TestLog.debug(TC + "unInit end");
	}

	// will be called on metadataRequest.send
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {

		MetadataRequestStatus mdReqSt = null;
		MetadataDescriptorList mdList = null;
		MetadataDescriptor mdDescriptor = null;
		mdResponseNotified = true;
		TestLog.debug(TC + "notifyMetadataResponse start");
		if (responseEvent != null) {
			mdReqSt = responseEvent.getRequestStatus();
			if (mdReqSt != null) {
				TestLog.debug(TC + "notifyMetadataResponse mdReqSt.getStatus:"
						+ mdReqSt.getStatus());
				switch (mdReqSt.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					TestLog.debug(TC
							+ "notifyMetadataResponse SUCCESS mdReqSt.getStatus:"
							+ mdReqSt.getStatus());
					mdList = responseEvent.getDescriptorList();
					if (mdList != null) {
						TestLog.debug(TC
								+ "notifyMetadataResponse mdList.size: "
								+ mdList.size());
						if (mdList.size() > 0) {
							int size = mdList.size();

							for (int i = 0; i < size; i++) {
								TestLog.debug("Classification[" + i + "]");
								mdDescriptor = (MetadataDescriptor) mdList
										.elementAt(i);
								try {
									baseClassification = (Classification) mdDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
									if (baseClassification != null) {
										TestLog.debug("baseClassification  Name  = "
												+ baseClassification.getName());
										baseClassificationType = baseClassification
												.getType();
										if (baseClassificationType != 0) {
											classificationAcquired = true;
										}
									}
								} catch (IllegalArgumentException e) {
									exceptionOccured = true;
									TestLog.debug(TC
											+ " IllegalArgumentException "
											+ e.getMessage());
									break;
								} catch (MetadataException e) {
									exceptionOccured = true;
									TestLog.debug(TC + ": MetadataException "
											+ e.getMessageId());
									break;
								}
							}
						}
					}
					break;
				case MetadataRequestStatus.FAILURE:
					TestLog.debug(TC
							+ "notifyMetadataResponse FAILURE mdReqSt.getStatus: "
							+ mdReqSt.getStatus());
					exceptionOccured = true;
					TestLog.debug(TC + "exceptionOccured = " + exceptionOccured);
					break;
				case MetadataRequestStatus.PARTIAL:
					TestLog.debug(TC
							+ "notifyMetadataResponse PARTIAL mdReqSt.getStatus: "
							+ mdReqSt.getStatus());
					break;
				case MetadataRequestStatus.TIMEDOUT:
					TestLog.debug(TC
							+ "notifyMetadataResponse TIMEDOUT mdReqSt.getStatus: "
							+ mdReqSt.getStatus());
					break;
				default:
					TestLog.debug(TC
							+ "notifyMetadataResponse !!! default mdReqSt.getStatus: "
							+ mdReqSt.getStatus());
					break;
				}
			} else {
				TestLog.debug(TC + "mdReq is null ");
			}
		} else {
			TestLog.debug(TC + " responseEvent is null ");
		}
		TestLog.debug(TC + "notifyMetadataResponse end");
	}

	/*
	 * Sending Metadata request with appropriate filters and requestType
	 */
	private void sendReqForClassificationID() {
		TestLog.debug(TC + " sendReqForClassificationID is called");
		int[] paramBag = new int[5];
		reqTable1 = new Hashtable();
		reqTable1.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(RMDSuite.catalogID));
		reqTable1.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				RMDSuite.language));
		reqTable1.put(new Integer(MetadataFilterTypes.REGION_ID), new String(
				RMDSuite.regionID));
		paramBag[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
		paramBag[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
		paramBag[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
		paramBag[3] = MetadataPropertyType.PROPERTY_CLASSIFICATION_NUM_OF_CONTENTS;
		paramBag[4] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;

		try {
			reqParamBag1 = mdManager.createParamBag(paramBag);
			reqInfo1.setRequestData(reqInfo1.CONTENT_DELIVERY, reqTable1);
			TestLog.debug(TC
					+ "sendReqForClassificationID createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo1,
					reqParamBag1);
			metadataRequest.registerMetadataRequestListener(this);
			TestLog.debug(TC
					+ "sendReqForClassificationID metadataRequest.send called");
			metadataRequest.send();
			mdRequestSend = true;
			/*
			 * waiting here for the metadata response
			 */
			stall(RMDSuite.WAIT_TIME_3_SEC);
			TestLog.debug("sendReqForClassificationID end");
		} catch (IllegalArgumentException e) {
			exceptionOccured = true;
			TestLog.debug(TC
					+ "sendReqForClassificationID IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			exceptionOccured = true;
			TestLog.debug(TC
					+ "sendReqForClassificationID MetadataException !!!! "
					+ e.getMessage());
		}
	}

}