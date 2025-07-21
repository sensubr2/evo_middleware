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
 *  File Name               :   RMDTestCase59d.java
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

//Validating multiple responses for multiple requests with different paramBags and different filterTypes 
//of CONTENT_DETAIL 

public class RMDTestCase59d extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;

	private RequestInfo requestInfo1;
	private RequestInfo requestInfo2;
	private RequestInfo requestInfo3;

	private Hashtable hashtable1;
	private Hashtable hashtable2;
	private Hashtable hashtable3;

	private MetadataRequest metadataRequest1;
	private MetadataRequest metadataRequest2;
	private MetadataRequest metadataRequest3;

	private ParamBag paramBag1;
	private ParamBag paramBag2;
	private ParamBag paramBag3;

	private String contentIdValue1;
	private String contentIdValue2;
	private String contentIdValue3;

	private String contentInstanceIdValue;

	private String langValue;

	private int[] paramArr1;
	private int[] paramArr2;
	private int[] paramArr3;

	private TestCaseParam tcp;

	private int skipIndex;

	private String typeProfileId;

	private int count;

	private String locator;

	private String groupId;

	private MetadataResponseEvent metadataResponse;

	private MetadataDescriptor metadataDescriptor;

	private BaseContent baseContent;

	private int counter;

	private boolean flag1, flag2, flag3;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		TestLog.debug("[RMDTestCase59d]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();

			contentIdValue1 = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");
			contentIdValue2 = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE_TWO");
			contentIdValue3 = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE_THREE");
			contentInstanceIdValue = ParameterExtractor.getStringParamValue(
					tcp, "CONTENT_INSTANCE_ID_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			skipIndex = ParameterExtractor.getIntParamValue(tcp, "SKIP_INDEX");
			typeProfileId = ParameterExtractor.getStringParamValue(tcp,
					"TYPE_PROFILE_ID");
			count = ParameterExtractor.getIntParamValue(tcp, "COUNT");
			locator = ParameterExtractor.getStringParamValue(tcp, "LOCATOR");
			groupId = ParameterExtractor.getStringParamValue(tcp, "GROUP_ID");

			requestInfo1 = manager.createRequestInfo();
			hashtable1 = new Hashtable();
			hashtable1.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			hashtable1.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));

			requestInfo2 = manager.createRequestInfo();
			hashtable2 = new Hashtable();
			hashtable2.put(new Integer(MetadataFilterTypes.CONTENT_ID),
					new String(contentIdValue2));
			hashtable2.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			hashtable2.put(new Integer(MetadataFilterTypes.SKIP_INDEX),
					new Integer(skipIndex));
			hashtable2.put(new Integer(MetadataFilterTypes.TYPE_PROFILE_ID),
					new String(typeProfileId));

			requestInfo3 = manager.createRequestInfo();
			hashtable3 = new Hashtable();
			hashtable3.put(new Integer(MetadataFilterTypes.CONTENT_ID),
					new String(contentIdValue3));
			hashtable3.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					RMDSuite.eventLocator);
			hashtable3.put(new Integer(MetadataFilterTypes.COUNT), new Integer(
					count));

			paramArr1 = new int[3];
			paramArr1[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr1[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr1[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			paramBag1 = manager.createParamBag(paramArr1);

			paramArr2 = new int[3];
			paramArr2[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr2[1] = MetadataPropertyType.PROPERTY_AWARD_INFO_LIST;
			paramArr2[2] = MetadataPropertyType.PROPERTY_BROADCASTER;
			paramBag2 = manager.createParamBag(paramArr2);

			paramArr3 = new int[3];
			paramArr3[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr3[1] = MetadataPropertyType.PROPERTY_GENRE_LIST;
			paramArr3[2] = MetadataPropertyType.PROPERTY_MEDIA_LIST;
			paramBag3 = manager.createParamBag(paramArr3);

			requestInfo1.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable1);
			requestInfo2.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable2);
			requestInfo3.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable3);
			metadataRequest1 = manager.createMetadataRequest(requestInfo1,
					paramBag1);
			metadataRequest2 = manager.createMetadataRequest(requestInfo2,
					paramBag2);
			metadataRequest3 = manager.createMetadataRequest(requestInfo3,
					paramBag3);
			metadataRequest1.registerMetadataRequestListener(this);
			metadataRequest2.registerMetadataRequestListener(this);
			metadataRequest3.registerMetadataRequestListener(this);

			TestLog.debug(" CONTENT_ID_VALUE " + contentIdValue1
					+ " CONTENT_ID_VALUE_TWO " + contentIdValue2
					+ " CONTENT_ID_VALUE_THREE " + contentIdValue3
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ "SKIP_INDEX" + skipIndex + "TYPE_PROFILE_ID"
					+ typeProfileId + "COUNT" + count + "LOCATOR" + locator
					+ "GROUP_ID" + groupId + " LANGUAGE_VALUE " + langValue);

			metadataRequest1.send();
			metadataRequest2.send();
			metadataRequest3.send();
			stall(RMDSuite.REQUEST_STALL_TIME);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e1) {
			TestLog.debug("MetadataException " + e1.getMessage());
		}
		return status;
	}

	public void execute() {

		TestLog.debug("[RMDTestCase59d]Inside Execute");
		try {
			if (counter == 3) {
				if ((flag1 != flag2) && (flag1 != flag3) && (flag2 != flag3)) {
					TestLog.debug("ContentIdValue1: " + contentIdValue1);
					TestLog.debug("ContentIdValue2: " + contentIdValue2);
					TestLog.debug("ContentIdValue3: " + contentIdValue3);
					setResult(PASS);
				} else {
					setResult(FAIL);
				}
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		TestLog.debug("RMDTestCase59d: notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
		metadataResponse = statusEvent;

		if (statusEvent != null) {
			reqStatus = statusEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			if (reqStatus.getStatus() == MetadataRequestStatus.SUCCESS) {
				// Get the metadatadescriptor list.
				mdList = statusEvent.getDescriptorList();

				if (mdList != null) {
					TestLog
							.debug("RMDTestCase59d: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							baseContent = (BaseContent) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
							if (baseContent != null) {
								RMDSuite.printBaseContent(baseContent);
								flag1 = contentIdValue1.equals(baseContent);
								flag2 = contentIdValue2.equals(baseContent);
								flag3 = contentIdValue3.equals(baseContent);
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug("RMDTestCase59d: IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("RMDTestCase59d: MetadataException "
									+ e.getMessageId());
						}
					}
				}
				counter++;
			} else {
				TestLog
						.debug("RMDTestCase59d: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
			}
		}
	}

	public void unInit() {

		TestLog.debug("[RMDTestCase59d]Inside unInit");
		try {
			if (metadataRequest1 != null)
				metadataRequest1.destroy();
			if (metadataRequest2 != null)
				metadataRequest2.destroy();
			if (metadataRequest3 != null)
				metadataRequest3.destroy();
			if (metadataResponse != null)
				metadataResponse.destroy();

			manager = null;
			requestInfo1 = null;
			requestInfo2 = null;
			requestInfo3 = null;
			hashtable1 = null;
			hashtable2 = null;
			hashtable3 = null;
			metadataRequest1 = null;
			metadataRequest2 = null;
			metadataRequest3 = null;
			paramBag1 = null;
			paramBag2 = null;
			paramBag3 = null;
			metadataResponse = null;

			System.gc();
		} catch (MetadataException e) {
			TestLog.debug("RMDTestCase59d: uninit: MetadataException "
					+ e.getMessageId());
		}
	}
}
