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
 *  File Name               :   RMDTestcase62.java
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

/**
 * To display based on the valid filterTypes and invalid requestType of
 * CONTENT_DETAIL
 */

public class RMDTestcase62 extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private MetadataRequest metadataRequest;
	private ParamBag paramBag;
	private String contentIdValue, contentInstanceIdValue, langValue;
	private int[] paramArr = new int[3];
	private MetadataDescriptor metadataDescriptor;
	private MetadataDescriptorList metadataDescriptorList;
	private MetadataList metadataList;
	private TestCaseParam tcp;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("[RMDTestcase62]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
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

			paramArr[0] = MetadataPropertyType.PROPERTY_CLASSIFICATION_SOFT_KEY_NAME;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ " LANGUAGE_VALUE " + langValue);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		} catch (MetadataException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

	public void execute() {

		TestLog.debug("[RMDTestcase62]Inside Execute");
		try {
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
			stall(5000);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessageId());
			setResult(FAIL);
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		if (statusEvent != null) {
			if (statusEvent.getRequestStatus().getStatus() == MetadataRequestStatus.SUCCESS) {
				metadataDescriptorList = statusEvent.getDescriptorList();
				if (metadataDescriptorList != null) {
					metadataDescriptor = (MetadataDescriptor) metadataDescriptorList
							.elementAt(0);
					if (metadataDescriptor != null) {
						try {
							metadataList = (MetadataList) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_CREDIT_LIST);
							if (metadataList.getTotalCount() > 0) {
								setResult(PASS);
							}
						} catch (IllegalArgumentException e) {
							TestLog.debug("IllegalArgumentException "
									+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("MetadataException "
									+ e.getMessageId());
						}
					} else {
						TestLog.debug("MetadataDescriptor is Empty");
						setResult(FAIL);
					}
				} else {
					TestLog.debug("MetadataDescriptorList is Empty");
					setResult(FAIL);
				}
			}
		} else {
			TestLog.debug("StatusEvent is Empty");
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase62]Inside unInit");
		try {
			metadataRequest.destroy();
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessageId());
		}

	}

}
