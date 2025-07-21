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
 *  File Name               :   RMDTestcase56m.java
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

// Testcase to validate the metadata request and response for one filter
// passed corrresponding to the request type RequestInfo.CONTENT_DETAIL and all
// propertyTypes.

// Sequence Description:
// Filter Types and values to be read from the xml file.
// ParamBag with different params to be created and set with MetadataRequest object.
// Set the listener and request for metadata.
// Wait for response.
// Once response come fetch the base content and print the metadata contained in the response.
public class RMDTestcase56m extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;

	private RequestInfo requestInfo;

	private Hashtable hashtable;

	private MetadataRequest metadataRequest;

	private ParamBag paramBag;

	private String contentIdValue;

	private String contentInstanceIdValue;

	private int[] paramArr;

	private MetadataDescriptor metadataDescriptor;

	private TestCaseParam tcp;

	private BaseContent baseContent;

	private MetadataResponseEvent metadataResponse;

	private int skipIndex;

	private String typeProfileId;

	private int count;

	private String locator;

	private String groupId;

	private String langValue;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		TestLog.debug("[RMDTestcase56m]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();
			contentIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");

			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					RMDSuite.CATALOGUE_ID_DROID);
			
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					RMDSuite.REGION_ID_DROID );

			paramArr = new int[9];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[3] = MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS;
			paramArr[4] = MetadataPropertyType.PROPERTY_MEDIA_LIST;
			paramArr[5] = MetadataPropertyType.PROPERTY_GENRE_LIST;
			paramArr[6] = MetadataPropertyType.PROPERTY_COLLAPSING_LOCATOR;
			paramArr[7] = MetadataPropertyType.PROPERTY_CONTENT_ID_EXPIRY;
			paramArr[8] = MetadataPropertyType.PROPERTY_CONTENT_USAGE;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ "SKIP_INDEX" + skipIndex + "TYPE_PROFILE_ID"
					+ typeProfileId + "COUNT" + count + "LOCATOR" + locator
					+ "GROUP_ID" + groupId + " LANGUAGE_VALUE " + langValue);
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e1) {
			TestLog.debug("MetadataException " + e1.getMessage());
		}
		return status;
	}

	public void execute() {

		TestLog.debug("[RMDTestcase56m]Inside Execute");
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

		TestLog.debug("RMDTestcase56m: notifyMetadataResponse(): statusEvent: "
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
							.debug("RMDTestcase56m: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							baseContent = (BaseContent) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
							if (baseContent != null) {
								RMDSuite.printBaseContent(baseContent);
								setResult(PASS);
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug("RMDTestcase56m: IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("RMDTestcase56m: MetadataException "
									+ e.getMessageId());
						}
					}
				} else {
					TestLog
							.debug("RMDTestcase56m: notifyMetadataResponse(): (mdList == null)");
					setResult(FAIL);
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug("RMDTestcase56m: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
		
		stall(0);
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase56m]Inside unInit");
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
			TestLog.debug("RMDTestcase56m: uninit: MetadataException "
					+ e.getMessageId());
		}
	}
}
