/*****************************************************************************
 *  Copyright (c) 2012  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            : MHC_DROID
 *  Task/Module Name   		: com.nds.droid.app.testcases.MrdvrMDM
 * 	File Name  				: Mrdvr_040_MdmForPropertyObjectId.java
 * 	Author  				: SunilH
 ******************************************************************************/
package com.nds.droid.app.testcases.MrdvrMDM;

import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.metadata.MetadataDescriptor;
import com.nds.epg.metadata.MetadataDescriptorList;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.MetadataRequestListener;
import com.nds.epg.metadata.MetadataRequestStatus;
import com.nds.epg.metadata.MetadataResponseEvent;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

/******************************************************************************
 * Testcase to validate the metadata request and response for valid filters
 * passed corresponding to the request type RequestInfo.CONTENT_DETAIL and
 * fetching Property ObjectId .
 * 
 * Sequence Description:<br>
 * 1) Get contain locator from suite<br>
 * 2) ParamBag with different params to be created and set with MetadataRequest
 * object.<br>
 * 3) Set the listener and request for metadata.<br>
 * 4) Wait for response. <br>
 * 5) Once response come fetch the Property ObjectId and print the metadata
 * contained in the response.<br>
 *****************************************************************************/
public class Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother extends TestCase implements
		MetadataRequestListener {

	private RequestInfo requestInfo;
	private ParamBag paramBagForBookingType;
	private MetadataRequest metadataRequestBookingType;
	private MdmHelperClass mdmHelperClass;
	private ParamBag paramBagForChannelNumber;
	private MetadataRequest metadataRequestChannelNumber;
	private boolean firstRequestSucess;
	private boolean secondRequestSucess;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : init() started");
		boolean status = false;
		try {
			mdmHelperClass = new MdmHelperClass();
			paramBagForBookingType = mdmHelperClass
					.getParamBag(MetadataPropertyType.PROPERTY_CONTENT_URI);
			
			paramBagForChannelNumber = mdmHelperClass
			.getParamBag(MetadataPropertyType.PROPERTY_BASE_CONTENT);
			
			
			requestInfo = mdmHelperClass.getRequestInfo();

			if (paramBagForBookingType != null && requestInfo != null && paramBagForChannelNumber!=null) {
				TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : both are not null");
				metadataRequestBookingType = mdmHelperClass.getMetadataRequest(
						requestInfo, paramBagForBookingType);
				metadataRequestBookingType.registerMetadataRequestListener(this);
			
				status = true;
			} else {
				TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: either are null");
			}
		} catch (IllegalArgumentException e) {
			TestLog.info(" Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother IllegalArgumentException "
							+ e.getMessage());
		}

		TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : init() end "
				+ status);
		return status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */
	public void execute() {
		TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : execute() start");
		try {
			metadataRequestBookingType.send();
			metadataRequestChannelNumber.send();
			
			TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : execute() Request sent");
			stall(MrdvrMDMSuite.STALL_TIME);
		} catch (IllegalArgumentException e) {
			TestLog.info("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		} catch (MetadataException e) {
			TestLog.info("MetadataException while sending MDM request "
					+ e.getMessageId());
			e.printStackTrace();
			setResult(FAIL);
		}

		TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : execute() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */
	public void unInit() {
		TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : unInit() start");
		metadataRequestBookingType. registerMetadataRequestListener(null);
		metadataRequestChannelNumber. registerMetadataRequestListener(null);
		
		
		requestInfo = null;
		paramBagForBookingType = null;
		metadataRequestBookingType = null;
		mdmHelperClass = null;

		/* Called to free the Parambag. */
		//System.gc();

		TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : unInit() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.epg.metadata.MetadataRequestListener#notifyMetadataResponse(com
	 * .nds.epg.metadata.MetadataResponseEvent)
	 */
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {
		MetadataRequestStatus reqStatus = null;

		TestLog
				.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): response Status: "
						+ responseEvent.getRequestStatus().getStatus());

		if (responseEvent != null) {
			reqStatus = responseEvent.getRequestStatus();
		}

		if (reqStatus != null) {
			switch (reqStatus.getStatus()) {

			case MetadataRequestStatus.SUCCESS:
				// Get the metadata descriptor list.
				MetadataDescriptorList mdList = responseEvent
						.getDescriptorList();
				if (mdList != null) {
					TestLog
							.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): Size: "
									+ mdList.size());
					int size = mdList.size();
					for (int count = 0; count < size; count++) {
						MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(count);

						try {
							Hashtable propTable = metadataDescriptor
									.getProperties(paramBagForBookingType
											.getIntParameters());
							MrdvrMDMSuite.printPropertyTable(propTable);
							firstRequestSucess = true;
							if (paramBagForBookingType != null && requestInfo != null && paramBagForChannelNumber!=null) {
								TestLog.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : both are not null");
								metadataRequestBookingType = mdmHelperClass.getMetadataRequest(
										requestInfo, paramBagForBookingType);
								metadataRequestChannelNumber = mdmHelperClass.getMetadataRequest(
										requestInfo, paramBagForChannelNumber);
								metadataRequestBookingType.registerMetadataRequestListener(this);
								metadataRequestChannelNumber.registerMetadataRequestListener(this);
								
							}

							setResult(PASS);

						} catch (MetadataException e) {
							TestLog
									.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): MetadataException: "
											+ e.getMessage());
							setResult(FAIL);
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
			default:
				TestLog
						.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
		if (firstRequestSucess == true && secondRequestSucess == false) {
			if (metadataRequestBookingType != null) {
				try {
					TestLog
							.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: destroying MetadataRequest");
					metadataRequestBookingType.destroy();
					TestLog
							.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: MetadataRequest destroyed");
				} catch (MetadataException e) {
					TestLog
							.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : unInit() MetadataException while destroying MetadataRequest: "
									+ e.getMessageId());
				}
			}
			TestLog
					.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): Destroying response");
			responseEvent.destroy();
			TestLog
					.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): response destroyed");
		}
		
		if (secondRequestSucess) {
			if (metadataRequestChannelNumber != null) {
				try {
					TestLog
							.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: destroying MetadataRequest");
					metadataRequestChannelNumber.destroy();
					TestLog
							.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: MetadataRequest destroyed");
				} catch (MetadataException e) {
					TestLog
							.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother : unInit() MetadataException while destroying MetadataRequest: "
									+ e.getMessageId());
				}
			}

			TestLog
					.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): Destroying response");
			responseEvent.destroy();
			TestLog
					.info("Mrdvr_081_MdmQueryMultipleRequestOneAfterAnother: notifyMetadataResponse(): response destroyed");
			stall(0);
		}
	}
}
