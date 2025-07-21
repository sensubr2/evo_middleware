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
 *  File Name               :   RMDTestCase57.java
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
import com.nds.epg.metadata.BaseContent;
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

// Validating multiple responses for multiple requests with same paramBags and
// same filterTypes
// and requestType of CONTENT_DETAIL

public class RMDTestCase57 extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;

	private RequestInfo[] requestInfo = new RequestInfo[3];

	private Hashtable hashtable;

	private MetadataRequest[] metadataRequest = new MetadataRequest[3];

	private ParamBag paramBag;

	private String contentIdValue;

	private String contentInstanceIdValue;

	private String langValue;

	private int[] paramArr;

	private TestCaseParam tcp;

	private MetadataResponseEvent[] metadataResponse = new MetadataResponseEvent[3];

	private MetadataDescriptor metadataDescriptor;

	private BaseContent baseContent;

	private int counter = 0;

	private boolean gotResponse;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		TestLog.debug("[RMDTestCase57]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			for (int i = 0; i < requestInfo.length; i++) {
				requestInfo[i] = manager.createRequestInfo();
			}

			hashtable = new Hashtable();
			contentIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");
			contentInstanceIdValue = ParameterExtractor.getStringParamValue(
					tcp, "CONTENT_INSTANCE_ID_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );

			paramArr = new int[3];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			paramBag = manager.createParamBag(paramArr);

			for (int i = 0; i < requestInfo.length; i++) {
				requestInfo[i].setRequestData(RequestInfo.CONTENT_DETAIL,
						hashtable);
				metadataRequest[i] = manager.createMetadataRequest(
						requestInfo[i], paramBag);
				metadataRequest[i].registerMetadataRequestListener(this);
				metadataRequest[i].send();
			}
			stall(requestInfo.length * RMDSuite.REQUEST_STALL_TIME);
			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ " LANGUAGE_VALUE " + langValue);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e1) {
			TestLog.debug("MetadataException " + e1.getMessage());
		}
		return status;
	}

	public void execute() {

		TestLog.debug("[RMDTestCase57]Inside Execute");
		try {
			if (counter == requestInfo.length) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.debug("RMDTestCase57: notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
		metadataResponse[counter++] = statusEvent;

		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			if (reqStatus.getStatus() == MetadataRequestStatus.SUCCESS) {
				// Get the metadatadescriptor list.
				mdList = statusEvent.getDescriptorList();

				if (mdList != null) {
					TestLog
							.debug("RMDTestCase57: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							baseContent = (BaseContent) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
							if (baseContent != null) {
								RMDSuite.printBaseContent(baseContent);
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug("RMDTestCase57: IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("RMDTestCase57: MetadataException "
									+ e.getMessageId());
						}
					}
				}
			} else {
				TestLog
						.debug("RMDTestCase57: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("[RMDTestCase57]Inside unInit");
		try {
			for (int count = 0; count < requestInfo.length; count++) {
				if (metadataRequest[count] != null)
					metadataRequest[count].destroy();
			}
			for (int count = 0; count < requestInfo.length; count++) {
				if (metadataResponse[count] != null)
					metadataResponse[count].destroy();
			}

			for (int i = 0; i < requestInfo.length; i++) {
				requestInfo[i] = null;
			}
			metadataRequest = null;
			manager = null;
			hashtable = null;
			paramBag = null;
			metadataResponse = null;

			System.gc();
		} catch (MetadataException e) {
			TestLog.debug("RMDTestCase57: uninit: MetadataException "
					+ e.getMessageId());
		}
	}
}
