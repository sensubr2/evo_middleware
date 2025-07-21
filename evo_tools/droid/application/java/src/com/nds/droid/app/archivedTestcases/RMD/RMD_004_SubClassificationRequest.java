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
 *  File Name           :  RMD_003_ClassificationRequestWithValidParameter.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.RMD;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.ISO639Lang;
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
 * Title: Perform metadata request to get SUBClassification ID in response steps:
 * 1) create Metadata Request with parameters(request info and param bag) -
 * regionID,catalogID and software version 2) register Metadata RequestListener
 * - notified when response is available 3) send request with above
 * configurations 4) check for catalogue ID in response notification 5) after
 * getting the response again make a request for classification ID
 */

public class RMD_004_SubClassificationRequest extends TestCase implements
		MetadataRequestListener {

	private String TC = "RMD_004_SubClassificationRequest ";
	private MetadataManager mdManager;
	private RequestInfo reqInfo1;
	private Hashtable reqTable1;
	private ParamBag reqParamBag1;
	private MetadataRequest metadataRequest;
	private boolean mdRequestSend;
	private boolean mdResponseNotified;
	private boolean mdResponseSuccess;
	private boolean mdRequestDestroy;
	private boolean subClassificationIDAcquired = false;
	private Classification baseClassification = null;
	String catalogID;
	String regionID;
	String language;
	String classificationId;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TC + "init start");
		mdManager = MetadataManager.getInstance();
		reqInfo1 = mdManager.createRequestInfo();
		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {
		TestLog.debug(TC + " execute start");
		sendReqForSubClassificationID();		
		TestLog.debug(TC + " execute end");
	}

	public void unInit() {
		TestLog.debug(TC + "unInit start");
		TestLog.debug(TC + " Base subClassificationIDAcquired = "
				+ subClassificationIDAcquired);
		try {
			if (metadataRequest != null) {
				TestLog.debug(TC + "unInit metadataRequest.destroy called ");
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
		TestLog.debug(TC + "unInit mdRequestSend: " + mdRequestSend);
		TestLog.debug(TC + "unInit mdResponseNotified: " + mdResponseNotified);
		TestLog.debug(TC + "unInit mdResponseSuccess: " + mdResponseSuccess);
		TestLog.debug(TC + "unInit subClassificationIDAcquired: "
				+ subClassificationIDAcquired);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * validation: 1) metadata request to send should be success fully 2)
		 * metadata response should be notified 3) metadata response status
		 * should be SUCCESS 4) SubclassificationID should be available in
		 * response with valid value 5) metadata destroy should be success
		 */
		if ((mdRequestSend == true) && (mdResponseNotified == true)
				&& (mdResponseSuccess == true) && (mdRequestDestroy == true)
				&& (subClassificationIDAcquired == true)) {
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
					mdResponseSuccess = true;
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
										String subClassificationID = (String) mdDescriptor
												.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);																				
										if (subClassificationID != null) {
											subClassificationIDAcquired = true;
										}
									}
								} catch (IllegalArgumentException e) {
									TestLog.debug(TC
											+ " IllegalArgumentException "
											+ e.getMessage());
									break;
								} catch (MetadataException e) {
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
			TestLog.debug(TC + "responseEvent is null ");
		}
		TestLog.debug(TC + "notifyMetadataResponse end");
	}

	/*
	 * Sending Metadata request with appropriate filters and requestType
	 */
	private void sendReqForSubClassificationID() {
		TestLog.debug(TC + " sendReqForSubClassificationID is called");
		int[] paramBag = new int[5];
		reqTable1 = new Hashtable();
		catalogID = RMDSuite.catalogID;
		 regionID = RMDSuite.regionID;
		 language = ISO639Lang.English;
		 classificationId = RMDSuite.classificationId;
		 TestLog.debug(TC+" catalogID = "+catalogID);
			TestLog.debug(TC+" regionID = "+regionID);
			TestLog.debug(TC+" language = "+language);
			TestLog.debug(TC+" classificationId = "+classificationId);
		reqTable1.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(catalogID));
		reqTable1.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				language));
		reqTable1.put(new Integer(MetadataFilterTypes.REGION_ID), new String(
				regionID));
		reqTable1.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				new String(classificationId));

		paramBag[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
		paramBag[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
		paramBag[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
		paramBag[3] = MetadataPropertyType.PROPERTY_CLASSIFICATION_NUM_OF_CONTENTS;
		paramBag[4] = MetadataPropertyType.PROPERTY_CLASSIFICATION_LEAF_INFORMATION;

		try {
			reqInfo1.setRequestData(reqInfo1.CLASSIFICATION_HIERARCHY,
					reqTable1);
			reqParamBag1 = mdManager.createParamBag(paramBag);
			
			TestLog.debug(TC
					+ "sendReqForSubClassificationID createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo1,
					reqParamBag1);
			metadataRequest.registerMetadataRequestListener(this);
			TestLog.debug(TC
					+ "sendReqForSubClassificationID metadataRequest.send called");
			metadataRequest.send();
			mdRequestSend = true;
			/*
			 * waiting here for the metadata response
			 */
			stall(RMDSuite.WAIT_TIME_3_SEC);
			TestLog.debug("sendReqForSubClassificationID end");
		} catch (IllegalArgumentException e) {
			TestLog.debug(TC
					+ "sendReqForSubClassificationID IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.debug(TC
					+ "sendReqForSubClassificationID MetadataException !!!! "
					+ e.getMessage());
		}
	}

}
