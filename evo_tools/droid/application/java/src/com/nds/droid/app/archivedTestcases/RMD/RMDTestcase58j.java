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
 *  File Name               :   RMDTestcase58j.java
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
import com.nds.epg.metadata.BaseOffer;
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
 * To display based on all filterTypes and requestType of CONTENT_OFFER_PROPERTY
 * and validate BaseOffer
 */

public class RMDTestcase58j extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;
	private RequestInfo requestInfo;
	private Hashtable hashtable;
	private MetadataRequest metadataRequest;
	private ParamBag paramBag;
	private int offerIdValue, currencyValue, caSysIdValue;
	private String langValue;
	private int[] paramArr = new int[2];
	private MetadataDescriptor metadataDescriptor;
	private TestCaseParam tcp;
	private BaseOffer baseoffer;
	private MetadataResponseEvent metadataResponse;
	private boolean status;
	private int typeCatalogIdValue;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("[RMDTestcase58j]Inside Init");
		try {
			tcp = param;
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();

			hashtable = new Hashtable();
			offerIdValue = ParameterExtractor.getIntParamValue(tcp,
					"OFFER_ID_VALUE");
			currencyValue = ParameterExtractor.getIntParamValue(tcp,
					"CURRENCY_VALUE");
			caSysIdValue = ParameterExtractor.getIntParamValue(tcp,
					"CA_SYSTEM_ID_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
			typeCatalogIdValue = ParameterExtractor.getIntParamValue(tcp,
					"TYPE_CATALOGUE_ID_VALUE");
			hashtable.put(new Integer(MetadataFilterTypes.OFFER_ID), new Long(
					offerIdValue));
			hashtable.put(new Integer(MetadataFilterTypes.CURRENCY), new Long(
					currencyValue));
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID),
					new Long(caSysIdValue));
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					new Integer(typeCatalogIdValue));

			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_OFFER;
			paramArr[1] = MetadataPropertyType.PROPERTY_OFFER_FECM;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_PROPERTY,
					hashtable);

			TestLog.debug(" OFFER_ID_VALUE " + offerIdValue
					+ " CURRENCY_VALUE " + currencyValue
					+ " CA_SYSTEM_ID_VALUE " + caSysIdValue
					+ " LANGUAGE_VALUE " + langValue
					+ " TYPE_CATALOGUE_ID_VALUE " + typeCatalogIdValue);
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

		TestLog.debug("[RMDTestcase58j]Inside Execute");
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

		TestLog.debug("RMDTestcase58j: notifyMetadataResponse(): statusEvent: "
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
							.debug("RMDTestcase58j: notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							baseoffer = (BaseOffer) metadataDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_BASE_OFFER);
							if (baseoffer != null) {
								RMDSuite.printBaseOffer(baseoffer);
								if (offerIdValue == baseoffer.getOfferId()) {
									setResult(PASS);
								} else {
									setResult(FAIL);
								}
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug("RMDTestcase58j: IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							TestLog.debug("RMDTestcase58j: MetadataException "
									+ e.getMessageId());
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug("RMDTestcase58j: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
	}

	public void unInit() {

		TestLog.debug("[RMDTestcase58j]Inside unInit");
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
			baseoffer = null;
			System.gc();
		} catch (MetadataException e) {
			TestLog.debug("MetadataException " + e.getMessageId());
		}
	}
}
