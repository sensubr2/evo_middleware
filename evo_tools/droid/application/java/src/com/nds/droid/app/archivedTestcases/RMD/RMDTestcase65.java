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
 *  File Name               :   RMDTestcase64.java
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
import com.nds.epg.metadata.Classification;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.OfferDRMDetails;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

/**
 * To display based on the valid filterTypes and invalid requestType of
 * CLASSIFICATION_HIERARCHY
 */

public class RMDTestcase65 extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private MetadataRequest metadataRequest;
	private ParamBag paramBag;
	private String classificationIdValue, typeRegionIdValue,
			typeAdultFlagValue, langValue;
	private String typeCatalogIdValue;
	private int typeParentalRateValue,
			typeExpandLevelValue;
	private int[] paramArr = new int[4];
	private MetadataDescriptor metadataDescriptor;
	private MetadataDescriptorList metadataDescriptorList;
	private MetadataList metadataList;
	private TestCaseParam tcp;
	private Classification baseClassification;

	private MetadataResponseEvent metadataResponse;


	public boolean init(String sequenceId, TestCaseParam param) {
		boolean status = false;
		
		TestLog.debug("[RMDTestcase65]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();

			hashtable = new Hashtable();
			classificationIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CLASSIFICATION_ID_VALUE");
			typeRegionIdValue = ParameterExtractor.getStringParamValue(tcp,
					"TYPE_REGION_ID_VALUE");
			typeCatalogIdValue = ParameterExtractor.getStringParamValue(tcp,
					"TYPE_CATALOGUE_ID_VALUE");
			typeAdultFlagValue = ParameterExtractor.getStringParamValue(tcp,
					"TYPE_ADULT_FLAG_VALUE");
			typeParentalRateValue = ParameterExtractor.getIntParamValue(tcp,
					"TYPE_PARENTAL_RATING_VALUE");
			typeExpandLevelValue = ParameterExtractor.getIntParamValue(tcp,
					"TYPE_EXPAND_LEVELS_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			/*hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
					new String(classificationIdValue));*/
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new String(typeCatalogIdValue));
			/*hashtable.put(new Integer(MetadataFilterTypes.TYPE_ADULT_FLAG),
					new String(typeAdultFlagValue));
			hashtable.put(
					new Integer(MetadataFilterTypes.TYPE_PARENTAL_RATING),
					new Integer(typeParentalRateValue));*/
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
					new Integer(typeExpandLevelValue));
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));

			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			paramArr[2] = MetadataPropertyType.PROPERTY_CLASSIFICATION_SOFT_KEY_NAME;
			paramArr[3] = MetadataPropertyType.PROPERTY_CLASSIFICATION_FILTERS;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY,
					hashtable);

			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			TestLog.debug(" CLASSIFICATION_ID_VALUE " + classificationIdValue
					+ " TYPE_REGION_ID_VALUE " + typeRegionIdValue
					+ " TYPE_CATALOGUE_ID_VALUE " + typeCatalogIdValue
					+ " TYPE_ADULT_FLAG_VALUE " + typeAdultFlagValue
					+ " TYPE_PARENTAL_RATING_VALUE " + typeParentalRateValue
					+ "TYPE_EXPAND_LEVELS_VALUE" + typeExpandLevelValue
					+ " LANGUAGE " + langValue);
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

		TestLog.debug("[RMDTestcase65]Inside Execute");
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

		TestLog.debug("RMDTestcase65: notifyMetadataResponse(): statusEvent: "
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
							.debug("RMDTestcase65: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						int size = mdList.size();
						
						for (int i = 0; i < size; i++) {
							System.out.print("Offer["+i+"]");
							metadataDescriptor = (MetadataDescriptor) mdList.elementAt(i);
	
							try {
								baseClassification = (Classification) metadataDescriptor
										.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
								if (baseClassification != null) {
									RMDSuite.printClassification(baseClassification);
		
									// TODO: Validate criteria to be checked here.
									setResult(PASS);
								}
							} catch (IllegalArgumentException e) {
								TestLog
										.debug("RMDTestcase65: IllegalArgumentException "
												+ e.getMessage());
								setResult(FAIL);
							} catch (MetadataException e) {
								TestLog.debug("RMDTestcase65: MetadataException "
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
						.debug("RMDTestcase65: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
		
		stall(0);
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase65]Inside unInit");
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
			TestLog.debug("MetadataException " + e.getMessageId());
		}
	}
}
