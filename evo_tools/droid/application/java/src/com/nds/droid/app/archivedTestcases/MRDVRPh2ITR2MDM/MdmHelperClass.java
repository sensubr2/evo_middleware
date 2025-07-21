/*****************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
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
 * 	File Name  				: MdmHelperClass.java
 * 	Author  				: SunilH
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MRDVRPh2ITR2MDM;

import java.util.Hashtable;

import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.Locator;
import com.nds.epg.metadata.MetadataException;
import com.nds.epg.metadata.MetadataFilterTypes;
import com.nds.epg.metadata.MetadataManager;
import com.nds.epg.metadata.MetadataPropertyType;
import com.nds.epg.metadata.MetadataRequest;
import com.nds.epg.metadata.ParamBag;
import com.nds.epg.metadata.RequestInfo;

/**
 * 
 * Mdm helper class
 * 
 * Helper methods for MRDVR MDM test cases
 * 
 * */
public class MdmHelperClass {

	/**
	 * 
	 * no- arg contractor
	 * */

	public MdmHelperClass() {
		TestLog.info("MdmHelperClass: object created");
	}

	/**
	 * to get ParamBag
	 * 
	 * param propertyName type MetadataPropertyType.PROPERTY_OBJECT_ID
	 * 
	 * return ParamBag.
	 * */
	public ParamBag getParamBag(int propertyName) {
		MetadataManager manager = null;
		ParamBag paramBag = null;

		TestLog.info(" MdmHelperClass :getParamBag() started");

		manager = MetadataManager.getInstance();

		if (propertyName < MetadataPropertyType.PROPERTY_BASE_CONTENT
				|| propertyName > MetadataPropertyType.PROPERTY_CONTENT_TYPE) {
			return null;
		} else {
			/**
			 * Param Array for property
			 */
			int[] paramArr = new int[1];
			//paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[0] = propertyName;

			try {
				paramBag = manager.createParamBag(paramArr);
			} catch (IllegalArgumentException e) {
				TestLog.info("MdmHelperClass: IllegalArgumentException while creating parambag");
			} catch (MetadataException e) {
				TestLog.info("MdmHelperClass: MetadataException while creating parambag "
								+ e.getMessageId());
			}
		}
		TestLog.info("MdmHelperClass: getParamBag() ended");
		return paramBag;
	}

	/**
	 * 
	 * to get Request Info instance
	 * 
	 * retrun type RequestInfo
	 * 
	 */
	/*public RequestInfo getRequestInfo() {
		MetadataManager manager = null;
		RequestInfo requestInfo = null;

		TestLog.info("MdmHelperClass: getRequestInfo() started");

		manager = MetadataManager.getInstance();
		Hashtable hashtable = new Hashtable();

		if (MDMIteration2Suite.xtvEventLocator != null) {
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
					MDMIteration2Suite.xtvEventLocator);
		} else {
			TestLog.info("MdmHelperClass :LocValue is null ");
			return requestInfo;
		}

		requestInfo = manager.createRequestInfo();
		requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);

		TestLog.info("MdmHelperClass: CONTENT_LOC type from suite: "
				+ MDMIteration2Suite.xtvEventLocator.getType());
		TestLog.info("MdmHelperClass: getRequestInfo() ended");

		return requestInfo;
	}*/
	
	/**
	 * 
	 * to get Request Info instance
	 * 
	 * retrun type RequestInfo
	 * 
	 */
	public RequestInfo getRequestInfo(Locator locator) {
		MetadataManager manager = null;
		RequestInfo requestInfo = null;

		TestLog.info("MdmHelperClass: getRequestInfo() started");

		if(locator != null){
			manager = MetadataManager.getInstance();
			Hashtable hashtable = new Hashtable();

			if (locator!= null) {
				hashtable.put(new Integer(MetadataFilterTypes.LOCATOR),
						locator);
			} else {
				TestLog.info("MdmHelperClass :LocValue is null ");
				return requestInfo;
			}

			requestInfo = manager.createRequestInfo();
			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);

			TestLog.info("MdmHelperClass: CONTENT_LOC type from suite: "
					+ locator.getType());
		}
		TestLog.info("MdmHelperClass: getRequestInfo() ended");

		return requestInfo;
	}

	/**
	 * 
	 * to get Metadata Request instance
	 * 
	 * retrun type MetadataRequest
	 * 
	 */
	public MetadataRequest getMetadataRequest(RequestInfo requestInfo,
			ParamBag paramBag) {
		MetadataRequest metadataRequest = null;
		MetadataManager manager = null;

		TestLog.info("MdmHelperClass: getMetaDataRequest() started");

		manager = MetadataManager.getInstance();

		try {
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
		} catch (IllegalArgumentException e) {
			TestLog.info("MdmHelperClass: IllegalArgumentException while create metadata request");
		} catch (MetadataException e) {
			TestLog.info("MdmHelperClass: MetadataException while create metadata request "
							+ e.getMessageId());
		}

		TestLog.info("MdmHelperClass: getMetaDataRequest() ended");

		return metadataRequest;
	}

	public void destroyInstance() {

	}
}
