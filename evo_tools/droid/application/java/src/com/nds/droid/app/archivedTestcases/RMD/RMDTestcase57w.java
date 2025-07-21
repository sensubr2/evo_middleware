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
 *  File Name               :   RMDTestcase57w.java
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
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

/**
 * To validate based on the all filterTypes and requestType of
 * CLASSIFICATION_HIERARCHY and validate Classification
 */

public class RMDTestcase57w extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private MetadataRequest metadataRequest;
	private ParamBag paramBag;
	private String classificationIdValue;
	private int[] paramArr = new int[2];
	private MetadataDescriptor metadataDescriptor;
	private TestCaseParam tcp;
	private MetadataResponseEvent metadataResponse;
	private Classification baseClassification;
	private boolean status;
	private boolean flag;
	private String typeProfileId;
	private String groupId;
	private String langValue;
	private int skipIndex;
	private int count;
	private String locator;
	private String typeAdultFlagValue;
	private int typeParentalRateValue;
	private int typeCatalogIdValue;
	private int typeExpandLevelValue;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("[RMDTestcase57w]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();

			hashtable = new Hashtable();
			classificationIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CLASSIFICATION_ID_VALUE");
			groupId = ParameterExtractor.getStringParamValue(tcp, "GROUP_ID");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			skipIndex = ParameterExtractor.getIntParamValue(tcp, "SKIP_INDEX");
			count = ParameterExtractor.getIntParamValue(tcp, "COUNT");
			locator = ParameterExtractor.getStringParamValue(tcp, "LOCATOR");
			typeAdultFlagValue = ParameterExtractor.getStringParamValue(tcp,
					"TYPE_ADULT_FLAG_VALUE");
			typeParentalRateValue = ParameterExtractor.getIntParamValue(tcp,
					"TYPE_PARENTAL_RATING_VALUE");
			typeCatalogIdValue = ParameterExtractor.getIntParamValue(tcp,
					"TYPE_CATALOGUE_ID_VALUE");
			typeProfileId = ParameterExtractor.getStringParamValue(tcp,
					"TYPE_PROFILE_ID");
			typeExpandLevelValue = ParameterExtractor.getIntParamValue(tcp,
					"TYPE_EXPAND_LEVELS_VALUE");
			hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
					new String(classificationIdValue));
			hashtable.put(new Integer(MetadataFilterTypes.GROUP_ID),
					new String(groupId));
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			hashtable.put(new Integer(MetadataFilterTypes.SKIP_INDEX),
					new Integer(skipIndex));
			hashtable.put(new Integer(MetadataFilterTypes.COUNT), new Integer(
					count));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					new String(locator));
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_ADULT_FLAG),
					new String(typeAdultFlagValue));
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_PROFILE_ID),
					new String(typeProfileId));
			hashtable.put(
					new Integer(MetadataFilterTypes.TYPE_PARENTAL_RATING),
					new Integer(typeParentalRateValue));
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(typeCatalogIdValue));
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_EXPAND_LEVELS),
					new Integer(typeExpandLevelValue));

			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CLASSIFICATION_HIERARCHY,
					hashtable);
			TestLog.debug(" CLASSIFICATION_ID_VALUE " + classificationIdValue
					+ "TYPE_PROFILE_ID " + typeProfileId + "GROUP_ID "
					+ groupId + "LANGUAGE" + langValue + "TYPE_PROFILE_ID "
					+ typeProfileId + "SKIP_INDEX" + skipIndex + "COUNT "
					+ count + "LOCATOR " + locator + "TYPE_ADULT_FLAG_VALUE "
					+ typeAdultFlagValue + "TYPE_CATALOGUE_ID_VALUE "
					+ typeCatalogIdValue + "TYPE_EXPAND_LEVELS_VALUE "
					+ typeExpandLevelValue);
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

		TestLog.debug("[RMDTestcase57w]Inside Execute");
		try {
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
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

		TestLog.debug("RMDTestcase57w: notifyMetadataResponse(): statusEvent: "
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
							.debug("RMDTestcase57w: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							baseClassification = (Classification) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION);
							if (baseClassification != null) {
								RMDSuite
										.printClassification(baseClassification);
								flag = classificationIdValue
										.equals(baseClassification);
								if (flag) {
									setResult(PASS);
								} else {
									setResult(FAIL);
								}
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug("RMDTestcase57w: IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("RMDTestcase57w: MetadataException "
									+ e.getMessageId());
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug("RMDTestcase57w: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase57w] Inside unInit");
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
			baseClassification = null;
			System.gc();
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessageId());
		}
	}
}
