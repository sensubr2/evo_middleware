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
 *  File Name               :   RMDTestcase51.java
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
import com.nds.epg.metadata.MetadataList;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

// Validate the CONTENT_DELIVERY request with filter types which are applicable
// to this request type but ParamBag is not applicable.
public class RMDTestcase51b extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private MetadataRequest metadataRequest;
	private ParamBag paramBag;
	private String contentIdValue;
	private String contentInstanceIdValue;
	private String catalogueId;
	private int[] paramArr;
	private MetadataDescriptor metadataDescriptor;
	private TestCaseParam tcp;
	private MetadataResponseEvent metadataResponse;
	private MetadataList deliveryList;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		TestLog.debug("[RMDTestcase51b]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();

			hashtable = new Hashtable();
			contentIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");
			contentInstanceIdValue = ParameterExtractor.getStringParamValue(
					tcp, "CONTENT_INSTANCE_ID_VALUE");
			catalogueId = ParameterExtractor.getStringParamValue(tcp,
					"CATALOGUE_ID_VALUE");
			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ " CATALOGUE_ID_VALUE " + catalogueId);
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);

			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID);

			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);

			paramArr = new int[2];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			TestLog.debug("createParamBag called");
			paramBag = manager.createParamBag(paramArr);

			TestLog.debug("setRequestData called");
			requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY, hashtable);

			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ " CATALOGUE_ID_VALUE " + catalogueId);

			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessage());
		}

		return status;
	}

	public void execute() {

		TestLog.debug("[RMDTestcase51b]Inside Execute");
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

		TestLog.debug("RMDTestcase51b: notifyMetadataResponse(): statusEvent: "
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
							.debug("RMDTestcase51b: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							deliveryList = (MetadataList) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY);
							if (deliveryList != null) {
								RMDSuite.printContentDeliveryList(deliveryList);

								// TODO: Validate criteria to be checked here.
								setResult(PASS);
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug("RMDTestcase51b: IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("RMDTestcase51b: MetadataException "
									+ e.getMessageId());
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug("RMDTestcase51b: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
	}

	public void unInit() {
		TestLog.debug("[RMDTestcase51b] Inside unInit");
		try {
			if (metadataRequest != null)
				metadataRequest.destroy();
			if (metadataResponse != null)
				metadataResponse.destroy();

			System.gc();
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessageId());
		}
	}
}
