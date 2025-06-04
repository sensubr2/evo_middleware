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
 *  File Name           :  RMD_010_EmptyMarketingMessage.java
 *  Author              :  DevendhiranS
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
import com.nds.epg.metadata.Media;
import com.nds.epg.metadata.MetadataList;

/**
 * Title: Perform metadata request to get Empty Marketing message. steps: 1)
 * create Metadata Request with parameters(request info and param bag) -
 * regionID,catalogID and software version 2) register Metadata RequestListener
 * - notified when response is available 3) send request with above configurations
 * 4) Check for catalogue ID configured in droid.cfg and get the corrsponding
 * media info and description.
 */

public class RMD_010_EmptyMarketingMessage extends TestCase implements
		MetadataRequestListener {

	private String TC = "RMD_010_EmptyMarketingMessage ";
	private MetadataManager mdManager;
	private RequestInfo requestInfo;
	private Hashtable requestTable;
	private ParamBag requestParamBag;
	private MetadataRequest metadataRequest;
	private boolean mdRequestSend;
	private boolean mdResponseNotified;
	private boolean mdResponseSuccess;
	private boolean mdRequestDestroy;
	private boolean emptyClassificationIDAcquired = false;
	private boolean emptyMarketingMessageAcquired = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TC + "init start");
		mdManager = MetadataManager.getInstance();
		requestInfo = mdManager.createRequestInfo();
		TestLog.debug(TC + "init end");
		return true;
	}

	public void execute() {
		TestLog.debug(TC + " execute start");
		sendReqForMarketingMessage();
		TestLog.debug(TC + " execute end");
	}

	public void unInit() {
		TestLog.debug(TC + "unInit start");
		TestLog.debug(TC + "emptyClassificationIDAcquired = "
				+ emptyClassificationIDAcquired);
		try {
			if (metadataRequest != null) {
				TestLog.debug(TC + "unInit metadataRequest.destroy called ");
				metadataRequest.destroy();
			}
			mdManager = null;
			requestInfo = null;
			requestTable = null;
			requestParamBag = null;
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
		TestLog.debug(TC + "unInit emptyClassificationIDAcquired: "
				+ emptyClassificationIDAcquired);
		TestLog.debug(TC + "unInit emptyMarketingMessageAcquired: "
				+ emptyMarketingMessageAcquired);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * validation: 1) metadata request to send should be success fully 2)
		 * metadata response should be notified 3) metadata response status
		 * should be SUCCESS 4) Classification ID should be matching with the
		 * empty Classification ID configured in droid.cfg. 5) Media url and 
		 * description should be invalid. 6) metadata destroy should be success
		 */
		if ((mdRequestSend == true) && (mdResponseNotified == true)
				&& (mdResponseSuccess == true) && (mdRequestDestroy == true)
				&& (emptyClassificationIDAcquired == true)
				&& (emptyMarketingMessageAcquired == true)) {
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
		MetadataRequestStatus requestStatus = null;
		MetadataDescriptorList metadataDescriptorList = null;
		MetadataDescriptor metadataDescriptor = null;
		mdResponseNotified = true;
		TestLog.debug(TC + "notifyMetadataResponse start");
		if (responseEvent != null) {
			requestStatus = responseEvent.getRequestStatus();
			if (requestStatus != null) {
				TestLog.debug(TC
						+ "notifyMetadataResponse requestStatus.getStatus:"
						+ requestStatus.getStatus());
				switch (requestStatus.getStatus()) {
				case MetadataRequestStatus.SUCCESS:
					TestLog.debug(TC
							+ "notifyMetadataResponse SUCCESS requestStatus.getStatus:"
							+ requestStatus.getStatus());
					mdResponseSuccess = true;
					metadataDescriptorList = responseEvent.getDescriptorList();
					if (metadataDescriptorList != null) {
						TestLog.debug(TC
								+ "notifyMetadataResponse metadataDescriptorList.size: "
								+ metadataDescriptorList.size());
						if (metadataDescriptorList.size() > 0) {
							String subClassificationID = null;

							for (int i = 0; i < metadataDescriptorList.size(); i++) {
								TestLog.debug("Classification[" + i + "]");
								metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
										.elementAt(i);

								/* Getting the base classification */
								try {
									subClassificationID = (String) metadataDescriptor
											.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_ID);
									TestLog.debug("Classification ID = "
											+ subClassificationID);
									if ((subClassificationID != null) &&
									    (subClassificationID.equals(RMDSuite.classificationIdEmptyMarketingMsg))) {

										TestLog.debug("Empty Marketing message catalog ID received");
										emptyClassificationIDAcquired = true;

										/*
										 * Getting the Marketing Message
										 * description
										 */
										String description = (String) metadataDescriptor
												.getProperty(MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION);
										TestLog.debug("Classification Description = "
												+ description);

										/*
										 * Getting the Marketing Message
										 * Media
										 */
										MetadataList metadataList = (MetadataList) metadataDescriptor
												.getProperty(MetadataPropertyType.PROPERTY_MEDIA_LIST);
										TestLog.debug("Total Media = "
												+ metadataList
														.getTotalCount());
										for (int j = 0; j < metadataList
												.getTotalCount(); j++) {
											Media media = (Media) metadataList
													.get(j);
											if (null != media) {
												TestLog.debug("Media [" + j
														+ "] type = "
														+ media.getType()
														+ " URI = "
														+ media.getUri());
											} else {
												TestLog.debug("null data received");
											}
										}
										break;
									}
								} catch (IllegalArgumentException e) {
									TestLog.debug(TC
											+ " IllegalArgumentException "
											+ e.getMessage());
									break;
								} catch (MetadataException e) {
									TestLog.debug(TC + ": MetadataException "
											+ e.getMessageId());

									if ((subClassificationID != null)
											&& (subClassificationID
													.equals(RMDSuite.classificationIdEmptyMarketingMsg))) {
										TestLog.debug("Exception at Empty Marketing message");
										emptyMarketingMessageAcquired = true;
										break;
									}
									/*
									 * Ignore the exception as empty data is
									 * expected
									 */
								}
							}
						}
					}
					break;
				case MetadataRequestStatus.FAILURE:
					TestLog.debug(TC
							+ "notifyMetadataResponse FAILURE requestStatus.getStatus: "
							+ requestStatus.getStatus());
					break;
				case MetadataRequestStatus.PARTIAL:
					TestLog.debug(TC
							+ "notifyMetadataResponse PARTIAL requestStatus.getStatus: "
							+ requestStatus.getStatus());
					break;
				case MetadataRequestStatus.TIMEDOUT:
					TestLog.debug(TC
							+ "notifyMetadataResponse TIMEDOUT requestStatus.getStatus: "
							+ requestStatus.getStatus());
					break;
				default:
					TestLog.debug(TC
							+ "notifyMetadataResponse !!! default requestStatus.getStatus: "
							+ requestStatus.getStatus());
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
	private void sendReqForMarketingMessage() {
		TestLog.debug(TC + " catalogID = " + RMDSuite.catalogID);
		TestLog.debug(TC + " regionID = " + RMDSuite.regionID);
		TestLog.debug(TC + " language = " + RMDSuite.language);
		TestLog.debug(TC + " classificationId = " + RMDSuite.classificationId);
		TestLog.debug(TC + " classificationIdEmptyMarketingMsg = "
				+ RMDSuite.classificationIdEmptyMarketingMsg);

		requestTable = new Hashtable();
		requestTable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
				new String(RMDSuite.catalogID));
		requestTable.put(new Integer(MetadataFilterTypes.LANGUAGE), new String(
				RMDSuite.language));
		requestTable.put(new Integer(MetadataFilterTypes.REGION_ID),
				new String(RMDSuite.regionID));
		requestTable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
				new String(RMDSuite.classificationId));

		try {
			requestInfo.setRequestData(requestInfo.CLASSIFICATION_HIERARCHY,
					requestTable);

			/* Updating the properties required */
			int[] intParamArray = new int[3];
			intParamArray[0] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			intParamArray[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_ID;
			intParamArray[2] = MetadataPropertyType.PROPERTY_MEDIA_LIST;
			requestParamBag = mdManager.createParamBag(intParamArray);

			metadataRequest = mdManager.createMetadataRequest(requestInfo,
					requestParamBag);
			metadataRequest.registerMetadataRequestListener(this);

			metadataRequest.send();
			TestLog.debug(TC
					+ "sendReqForMarketingMessage metadataRequest.send() called");

			mdRequestSend = true;
			/*
			 * waiting here for the metadata response
			 */
			stall(RMDSuite.WAIT_TIME_3_SEC);
			TestLog.debug("sendReqForMarketingMessage end");
		} catch (IllegalArgumentException e) {
			TestLog.debug(TC
					+ "sendReqForMarketingMessage IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.debug(TC
					+ "sendReqForMarketingMessage MetadataException !!!! "
					+ e.getMessage());
		}
	}
}
