/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   Metadata Storage
 *  File Name               :   MDSTestcase1.java
 *  Author                  :   Simbu
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MetadataStorage;

import java.util.Hashtable;

import com.nds.droid.app.helper.TimerManager;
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
import com.nds.epg.xtvsi.XTVEventLocator;

// Testcase to validate the metadata request and response for valid filters
// passed corrresponding to the request type RequestInfo.CONTENT_DETAIL and fetching
// CreditList property.

// Sequence Description:
// Filter Types and values to be read from the xml file.
// ParamBag with different params to be created and set with MetadataRequest object.
// Set the listener and request for metadata.
// Wait for response.
// Once response come fetch the credit list and print the metadata contained in the response.
public class MetadataStorage_019_MultipleMDMQueries extends TestCase implements MetadataRequestListener {

	private MetadataManager manager;

	private RequestInfo requestInfo;

	private Hashtable hashtable;

	private MetadataRequest metadataRequest;

	private ParamBag paramBag;

	//private String contentIdValue;

	//private String contentInstanceIdValue;

	//private String langValue;

	private int[] paramArr;

	private MetadataDescriptor metadataDescriptor;

	private MetadataResponseEvent metadataResponse;
	
	boolean isMetadataesponseGot;
	
	private BaseContent baseContent;
	
	private TimerManager timerManager;
	int acqCount;
	int listSize;
	XTVEventLocator currLoc;

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		System.out.println("MDSTestcase1 Inside Init");
		try {
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();
			/*contentIdValue = ParameterExtractor.getStringParamValue(tcp,
					"CONTENT_ID_VALUE");
			contentInstanceIdValue = ParameterExtractor.getStringParamValue(
					tcp, "CONTENT_INSTANCE_ID_VALUE");
			langValue = ParameterExtractor.getStringParamValue(tcp,
					"LANGUAGE_VALUE");
		
			hashtable.put(new Integer(MetadataFilterTypes.LANGUAGE),
					new String(langValue));*/
			
		/*	hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					MetadataStorageSuite.eventLocator);*/
			
			/*hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					MetadataStorageSuite.bookedPDLEventLocator); //TODO Simbu: XTV query
*/			
			 listSize = MetadataStorageSuite.currLocList.size();
			 if(listSize<1){
				 System.out.println("No XTV event found from the XTV Event list. Exiting Testcase2...");
				 return false;
			 }
			 currLoc = (XTVEventLocator) MetadataStorageSuite.currLocList.elementAt(--listSize);
			
			hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					currLoc); //TODO Simbu: XTV query current locator
						
			
			
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					MetadataStorageSuite.CATALOGUE_ID_DROID);
			
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					MetadataStorageSuite.REGION_ID_DROID );

			paramArr = new int[3];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
			paramBag = manager.createParamBag(paramArr);

			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			/*System.out.println(" CONTENT_ID_VALUE " + contentIdValue
					+ " CONTENT_INSTANCE_ID_VALUE " + contentInstanceIdValue
					+ " LANGUAGE_VALUE " + langValue);*/
			status = true;
		} catch (IllegalArgumentException e) {
			System.out.println("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e1) {
			System.out.println("MetadataException " + e1.getMessage());
		}catch(Exception e2){
			System.out.println("Exception " + e2.getMessage());
		}
		
		return status;
	}

	public void execute() {
		
		
		System.out.println("MDSTestcase1 Inside Execute");
		
		try {
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
			timerManager.setWaitTime(MetadataStorageSuite.TIMER_WAIT_TIME);
			stall(MetadataStorageSuite.REQUEST_STALL_TIME);
			
		} catch (IllegalArgumentException e) {
			System.out.println("IllegalArgumentException " + e.getMessage());
			setResult(FAIL);
		} catch (MetadataException e) {
			System.out.println("MetadataException " + e.getMessageId());
			setResult(FAIL);
		}
		
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;

		System.out.println("notifyMetadataResponse(): statusEvent: "
				+ statusEvent);
		metadataResponse = statusEvent;
		isMetadataesponseGot = true;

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
							.debug("notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							baseContent = (BaseContent) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
					if (baseContent != null) {
						System.out.println("StarRating: " + baseContent.getStarRating());

								// TODO: Validate criteria to be checked here.
								setResult(PASS);
								statusEvent.destroy();
								hashtable.clear();
								timerManager.setWaitTime(MetadataStorageSuite.TIMER_WAIT_TIME);
								stall(MetadataStorageSuite.STALL_TIME);
					           
							}
						} catch (IllegalArgumentException e) {
							TestLog
									.debug(" IllegalArgumentException "
											+ e.getMessage());
							setResult(FAIL);
						} catch (MetadataException e) {
							System.out.println(" MetadataException "
									+ e.getMessageId());
						}
					}
					
					
			}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				TestLog
						.debug(" notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
		
		stall(0);
	}
	
	
public void waitTimeComplete() {
		
		System.out.println("Inside waitTimeComplete()");
		 
		
        
		try {
			
			currLoc = (XTVEventLocator) MetadataStorageSuite.currLocList.elementAt(--listSize);
			hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					currLoc); //TODO Simbu: XTV query current locator
						
			
			
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					MetadataStorageSuite.CATALOGUE_ID_DROID);
			
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					MetadataStorageSuite.REGION_ID_DROID );
			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			
			metadataRequest.send();
		
		} catch (IllegalArgumentException e) {
			System.out.println("IllegalArgumentException " + e.getMessage());
		} catch (MetadataException e1) {
			System.out.println("MetadataException " + e1.getMessage());
		}catch(Exception e2){
			System.out.println("Exception " + e2.getMessage());
		}
		
		
        System.out.println("End waitTimeComplete()");
	}

	public void unInit() {

		System.out.println(" MDSTestcase1 Inside unInit");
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
			System.out.println("uninit: MetadataException "
					+ e.getMessageId());
		}
	}
}
