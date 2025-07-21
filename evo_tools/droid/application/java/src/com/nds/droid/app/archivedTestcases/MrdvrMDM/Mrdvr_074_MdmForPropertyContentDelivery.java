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
 * 	File Name  				: Mrdvr_074_MdmForPropertyContentDelivery.java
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
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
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
public class Mrdvr_074_MdmForPropertyContentDelivery extends TestCase implements
		MetadataRequestListener {

	private RequestInfo requestInfo;
	private ParamBag paramBag;
	private MetadataRequest metadataRequest;
	private MdmHelperClass mdmHelperClass;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#init(java.lang.String,
	 * com.nds.droid.framework.testapp.TestCaseParam)
	 */

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : init() started");
		boolean status = false;
		try {
			mdmHelperClass = new MdmHelperClass();
			int params[] = new int[1];
			params[0] = MetadataPropertyType.PROPERTY_CONTENT_INSTANCE_DELIVERY;
			try {
				paramBag = MetadataManager.getInstance().createParamBag(params);
				Hashtable hashtable = new Hashtable();

				if (MrdvrMDMSuite.CONTENT_LOC != null) {
					TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: CONTENT_LOC type from suite: "
							+ MrdvrMDMSuite.CONTENT_LOC.getType());
					hashtable.put(new Integer(
							MetadataFilterTypes.LOCATOR),
							MrdvrMDMSuite.CONTENT_LOC);
					requestInfo = MetadataManager.getInstance()
							.createRequestInfo();
					requestInfo.setRequestData(RequestInfo.CONTENT_DELIVERY,
							hashtable);

					if (paramBag != null && requestInfo != null) {
						System.out
								.print("Mrdvr_074_MdmForPropertyContentDelivery : both are not null");
						metadataRequest = mdmHelperClass.getMetadataRequest(
								requestInfo, paramBag);
						metadataRequest.registerMetadataRequestListener(this);
						status = true;
					}
				} else {
					TestLog.info("contentLocValue is null ");
				}
			} catch (MetadataException e) {
				TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : MetadataException while creating ParamBag");
			}
		} catch (IllegalArgumentException e) {
			TestLog.info(" Mrdvr_074_MdmForPropertyContentDelivery IllegalArgumentException "
					+ e.getMessage());
		}

		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : init() end "
				+ status);
		return status;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#execute()
	 */

	public void execute() {
		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : execute() start");
		try {
			metadataRequest.send();
			TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : execute() Request sent");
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

		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : execute() end");
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.framework.testapp.TestCase#unInit()
	 */
	public void unInit() {
		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : unInit() start");
		metadataRequest.registerMetadataRequestListener(this);

		if (metadataRequest != null) {
			try {
				TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: destroying MetadataRequest");
				metadataRequest.destroy();
				TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: MetadataRequest destroyed");
			} catch (MetadataException e) {
				TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : unInit() MetadataException while destroying MetadataRequest: "
						+ e.getMessageId());
			}
		}

		requestInfo = null;
		paramBag = null;
		metadataRequest = null;
		mdmHelperClass = null;

		/* Called to free the Parambag. */
		//System.gc();

		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery : unInit() end");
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

		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: notifyMetadataResponse(): response Status: "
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
					TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: notifyMetadataResponse(): Size: "
							+ mdList.size());
					int size = mdList.size();
					for (int count = 0; count < size; count++) {
						MetadataDescriptor metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(count);

						try {
							Hashtable propTable = metadataDescriptor
									.getProperties(paramBag.getIntParameters());
							MrdvrMDMSuite.printPropertyTable(propTable);
							setResult(PASS);
						} catch (MetadataException e) {
							TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: notifyMetadataResponse(): MetadataException: "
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
				TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: notifyMetadataResponse(): status: "
						+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}

		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: notifyMetadataResponse(): Destroying response");
		responseEvent.destroy();
		TestLog.info("Mrdvr_074_MdmForPropertyContentDelivery: notifyMetadataResponse(): response destroyed");
		stall(0);
	}
}
