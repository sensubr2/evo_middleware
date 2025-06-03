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
 *  File Name               :   RMDTestcase61b.java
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
import com.nds.epg.metadata.OfferDRMDetails;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

/*
 * To display based on the valid filters and valid requestType of
 * CONTENT_OFFER_LIST
 */

public class RMDTestcase61b extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private MetadataRequest metadataRequest;
	private ParamBag paramBag;
	private String instanceIdValue;
	private String catalogueIdValue;
	private int caSysIdValue;
	private String langValue, contentIdValue;
	private int[] paramArr = new int[3];
	private MetadataDescriptor metadataDescriptor;
	private TestCaseParam tcp;
	private MetadataResponseEvent metadataResponse;
	private OfferDRMDetails offerDrmFlags;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		
		TestLog.debug("[RMDTestcase61b]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();

			hashtable = new Hashtable();
			contentIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");
			instanceIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_INSTANCE_ID_VALUE");
			catalogueIdValue = ParameterExtractor.getStringParamValue(tcp,
				"CATALOGUE_ID_VALUE");
			caSysIdValue = ParameterExtractor.getIntParamValue(tcp,
					"CA_SYSTEM_ID_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			/*hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID), new String(
					catalogueIdValue));*/
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(caSysIdValue));
			/*hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));*/

			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;
			paramArr[1] = MetadataPropertyType.PROPERTY_OFFER_FECM;
			paramArr[2] = MetadataPropertyType.PROPERTY_OFFER_DRM_FLAGS;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_LIST,
					hashtable);

			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);

			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " INSTANCE ID_VALUE " + instanceIdValue
					+ " CA_SYSTEM_ID_VALUE " + caSysIdValue
					+ " CATALOGUE_ID_VALUE " + catalogueIdValue
					+ " LANGUAGE_VALUE " + langValue);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		} catch (MetadataException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		}
		return status;
	}

	public void execute() {

		TestLog.debug("[RMDTestcase61b]Inside Execute");
		try {
			metadataRequest.send();
			stall(RMDSuite.REQUEST_STALL_TIME);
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
		MetadataDescriptorList mdList = null;

		TestLog.debug("RMDTestcase61b: notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
		metadataResponse = statusEvent;

		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				// Get the metadatadescriptor list.
				mdList = statusEvent.getDescriptorList();

				if (mdList != null) {
					TestLog
							.debug("RMDTestcase61b: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						int size = mdList.size();
						
						for (int i = 0; i < size; i++) {
							System.out.print("Offer["+i+"]");
							metadataDescriptor = (MetadataDescriptor) mdList.elementAt(i);
	
							try {
								offerDrmFlags = (OfferDRMDetails) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_OFFER_DRM_FLAGS);
								if (offerDrmFlags != null) {
									RMDSuite.printOfferDRMFlags(offerDrmFlags);
		
									// TODO: Validate criteria to be checked here.
									setResult(PASS);
								}
							} catch (IllegalArgumentException e) {
								TestLog
										.debug("RMDTestcase61b: IllegalArgumentException "
												+ e.getMessage());
								setResult(FAIL);
							} catch (MetadataException e) {
								TestLog.debug("RMDTestcase61b: MetadataException "
										+ e.getMessageId());
							}
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug("RMDTestcase61b: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				TestLog
				.debug("RMDTestcase61b: notifyMetadataResponse(): errorCode: "
						+ reqStatus.getErrorCode());
				TestLog
				.debug("RMDTestcase61b: notifyMetadataResponse(): errorDesc: "
						+ reqStatus.getErrorDescription());
				TestLog
				.debug("RMDTestcase61b: notifyMetadataResponse(): errorSource: "
						+ reqStatus.getErrorSource());
				setResult(FAIL);
				break;
			}
		}
		
		stall(0);
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase61b]Inside unInit");
		try {
			if (metadataRequest != null)
				metadataRequest.destroy();
			if (metadataResponse != null)
				metadataResponse.destroy();

			manager = null;
			requestInfo = null;
			hashtable = null;
			metadataRequest = null;
			paramBag = null;
			metadataResponse = null;
			
			System.gc();
		} catch (MetadataException e) {
			TestLog.debug("RMDTestcase61b: uninit: MetadataException "
					+ e.getMessageId());
		}
	}
}
