/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  RMD/Droid
 *  Task/Module Name    :  RMD(Rich Meta Data)
 *  File Name           :  RMD_001_CatalogueIDRequest.java
 *  Author              :  Basawaraj B
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.RMD;

import java.io.IOException;
import java.util.Hashtable;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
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
 * Title: Perform metadata request to get Catalogue ID in response
 * steps: 1) create Metadata Request with parameters(request info and param bag) - regionID and software version
 * 			2) register Metadata RequestListener - notified when response is available
 * 			3) send request with above configurations
 * 			4) check for catalogue ID in response notification 
 */

public class RMD_001_CatalogueIDRequest extends TestCase implements
		MetadataRequestListener {

	private String TC = "RMD_001_CatalogueIDRequest, ";

	private static final int WAIT_TIME_3_SEC = 3000;
	private static final int WAIT_TIME_0_SEC = 0;

	private String regionID;
	private String swVersion;
	private MetadataManager mdManager;
	private RequestInfo reqInfo;
	private Hashtable reqTable;
	private ParamBag reqParamBag;
	private MetadataRequest metadataRequest;
	private boolean mdRequestSend;
	private boolean mdResponseNotified;
	private boolean mdResponseSuccess;
	private boolean mdResponseCatalogueID;
	private boolean mdRequestDestroy;

	public boolean init(String sequenceId, TestCaseParam param) {
		boolean initStatus = false;
		TestLog.debug(TC + "init start");

		DroidConfig droidCfg = new DroidConfig();

		try {
			// read regionID & swVersion from droid.cfg file
			droidCfg.openDroidCfgFile();

			regionID = droidCfg.getString("RMD", "REGION_ID");
			swVersion = droidCfg.getString("RMD", "SW_VERSION");
			TestLog.debug(TC + "init regionID: " + regionID);
			TestLog.debug(TC + "init swVersion: " + swVersion);
			droidCfg.closeFile();

			initStatus = true;
		} catch (IOException e) {
			TestLog.debug(TC + "init IOException !!!! " + e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug(TC + "init InvalidParameterException !!!! "
					+ e.getMessage());
		}

		TestLog.debug(TC + "init end");
		return initStatus;
	}

	public void execute() {
		TestLog.debug(TC + "execute start");

		mdManager = MetadataManager.getInstance();
		reqInfo = mdManager.createRequestInfo();
		reqTable = new Hashtable();
		int[] paramBag = new int[1];

		try {
			// configure the params to get catalogue ID
			reqTable.put(new Integer(MetadataFilterTypes.REGION_ID),
					new String(regionID));
			reqTable.put(new Integer(MetadataFilterTypes.VERSION), new String(
					swVersion));
			reqInfo.setRequestData(reqInfo.CATALOGUE_ID, reqTable);

			paramBag[0] = MetadataPropertyType.PROPERTY_CATALOGUE_ID;
			reqParamBag = mdManager.createParamBag(paramBag);

			// create metadata request for request info param set and send the
			// request
			TestLog.debug(TC + "execute createMetadataRequest called");
			metadataRequest = mdManager.createMetadataRequest(reqInfo,
					reqParamBag);
			metadataRequest.registerMetadataRequestListener(this);
			TestLog.debug(TC + "execute metadataRequest.send called");
			metadataRequest.send();

			// wait for response after metadata request send
			stall(WAIT_TIME_3_SEC);

			mdRequestSend = true;

			TestLog.debug(TC + "execute end");
		} catch (IllegalArgumentException e) {
			TestLog.debug(TC + "execute IllegalArgumentException !!!! "
					+ e.getMessage());
		} catch (MetadataException e) {
			TestLog.debug(TC + "execute MetadataException !!!! " + e.getMessage());
		}
	}

	public void unInit() {
		TestLog.debug(TC + "unInit start");

		try {
			if (metadataRequest != null) {
				TestLog.debug(TC + "unInit metadataRequest.destroy called");
				metadataRequest.destroy();
			}
			mdManager = null;
			reqInfo = null;
			reqTable = null;
			reqParamBag = null;

			mdRequestDestroy = true;
		} catch (MetadataException e) {
			TestLog.debug(TC + "unInit MetadataException for destroy !!!! "
					+ e.getMessage());
		}

		TestLog.debug(" ");
		TestLog.debug(TC + "Validation start");
		TestLog.debug(TC + "unInit mdRequestSend: " + mdRequestSend);
		TestLog.debug(TC + "unInit mdResponseNotified: " + mdResponseNotified);
		TestLog.debug(TC + "unInit mdResponseSuccess: " + mdResponseSuccess);
		TestLog.debug(TC + "unInit mdResponseCatalogueID: "
				+ mdResponseCatalogueID);
		TestLog.debug(TC + "unInit mdRequestDestroy: " + mdRequestDestroy);
		TestLog.debug(TC + "Validation end");
		TestLog.debug(" ");

		/**
		 * validation: 1) metadata request to send should be success fully 2)
		 * metadata response should be notified 3) metadata response status
		 * should be SUCCESS 4) catalogue ID should be available in response
		 * with valid value 5) metadata destroy should be success
		 */
		if ((mdRequestSend == true) && (mdResponseNotified == true)
				&& (mdResponseSuccess == true)
				&& (mdResponseCatalogueID == true)
				&& (mdRequestDestroy == true)) {
			setResult(PASS);
			TestLog.debug(TC + "unInit test case PASSED ");
		} else {
			setResult(FAIL);
			TestLog.debug(TC + "unInit test case !!!! FAILED !!!!");
		}
		TestLog.debug(TC + "unInit end");
	}

	// will be called on metadataRequest.send
	public void notifyMetadataResponse(MetadataResponseEvent responseEvent) {

		MetadataRequestStatus mdReqSt = null;
		MetadataDescriptorList mdList = null;
		MetadataDescriptor mdDescriptor;
		String catalogueId = null;

		TestLog.debug(TC + "notifyMetadataResponse start");

		mdResponseNotified = true;

		if (responseEvent != null) {
			mdReqSt = responseEvent.getRequestStatus();
		}

		if (mdReqSt != null) {
			TestLog.debug(TC
					+ "notifyMetadataResponse mdReqSt.getStatus:"
					+ mdReqSt.getStatus());
			switch (mdReqSt.getStatus()) {
			case MetadataRequestStatus.SUCCESS:
				TestLog.debug(TC
						+ "notifyMetadataResponse SUCCESS mdReqSt.getStatus:"
						+ mdReqSt.getStatus());
				mdResponseSuccess = true;
				mdList = responseEvent.getDescriptorList();
				if (mdList != null) {

					TestLog.debug(TC + "notifyMetadataResponse mdList.size: "
							+ mdList.size());
					if (mdList.size() > 0) {
						mdDescriptor = (MetadataDescriptor) mdList.elementAt(0);

						try {
							catalogueId = (String) mdDescriptor
									.getProperty(MetadataPropertyType.PROPERTY_CATALOGUE_ID);

							if (catalogueId != null) {
								TestLog
										.debug(TC
												+ "notifyMetadataResponse catalogueId: "
												+ catalogueId);
								mdResponseCatalogueID = true;
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug(TC
											+ "notifyMetadataResponse IllegalArgumentException !!!! "
											+ e.getMessage());
						} catch (MetadataException e) {
							TestLog
									.debug(TC
											+ "notifyMetadataResponse MetadataException !!!! "
											+ e.getMessage());
						}
					}
				}
				break;

			case MetadataRequestStatus.FAILURE:
				TestLog.debug(TC
						+ "notifyMetadataResponse FAILURE mdReqSt.getStatus: "
						+ mdReqSt.getStatus());
				break;
			case MetadataRequestStatus.PARTIAL:
				TestLog.debug(TC
						+ "notifyMetadataResponse PARTIAL mdReqSt.getStatus: "
						+ mdReqSt.getStatus());
				break;
			case MetadataRequestStatus.TIMEDOUT:
				TestLog.debug(TC
						+ "notifyMetadataResponse TIMEDOUT mdReqSt.getStatus: "
						+ mdReqSt.getStatus());
				break;

			default:
				TestLog
						.debug(TC
								+ "notifyMetadataResponse !!! default mdReqSt.getStatus: "
								+ mdReqSt.getStatus());
				break;
			}
		}

		// rest the wait to zero
		stall(WAIT_TIME_0_SEC);
		TestLog.debug(TC + "notifyMetadataResponse end");
	}
}