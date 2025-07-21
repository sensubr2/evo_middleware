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
 *  File Name               :   RMDTestcase57e.java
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
 * To validate based on the filterType(LOCATOR) and requestType of
 * CLASSIFICATION_DETAIL and validate Classification
 */

public class RMDTestcase57e extends TestCase implements MetadataRequestListener {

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
	private String locator;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("[RMDTestcase57e]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();

			hashtable = new Hashtable();
			classificationIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CLASSIFICATION_ID_VALUE");
			locator = ParameterExtractor.getStringParamValue(tcp, "LOCATOR");
			hashtable.put(new Integer(MetadataFilterTypes.CLASSIFICATION_ID),
					new String(classificationIdValue));
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					new String(locator));
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );

			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CLASSIFICATION;
			paramArr[1] = MetadataPropertyType.PROPERTY_CLASSIFICATION_DESCRIPTION;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CLASSIFICATION_DETAIL,
					hashtable);
			TestLog.debug(" CLASSIFICATION_ID_VALUE " + classificationIdValue
					+ "LOCATOR " + locator);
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

		TestLog.debug("[RMDTestcase57e]Inside Execute");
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

		TestLog.debug("RMDTestcase57e: notifyMetadataResponse(): statusEvent: "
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
							.debug("RMDTestcase57e: notifyMetadataResponse(): Size: "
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
									.debug("RMDTestcase57e: IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("RMDTestcase57e: MetadataException "
									+ e.getMessageId());
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug("RMDTestcase57e: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase57e] Inside unInit");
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
