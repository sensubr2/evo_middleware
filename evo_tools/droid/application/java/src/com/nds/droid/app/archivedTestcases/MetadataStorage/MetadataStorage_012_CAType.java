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
 *  Task/Module Name        :   Metadata Storage
 *  File Name               :   MDSTestcase12.java
 *  Author                  :   Simbu
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MetadataStorage;

import java.util.Hashtable;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.metadata.ContentDRMDetails;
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
// Event CA type(IPPV,OPPV,FREE,SUBSCRIPTION) and purchase price property.

// Sequence Description:
// Filter Types and values to be read from the xml file.
// ParamBag with different params to be created and set with MetadataRequest object.
// Set the listener and request for metadata.
// Wait for response.
//Once response come fetch and print the corresponding metadata contained in the response.
public class MetadataStorage_012_CAType extends TestCase implements MetadataRequestListener {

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

	public boolean init(String sequenceId, TestCaseParam param) {

		boolean status = false;
		XTVEventLocator currLoc = null;
		System.out.println("MDSTestcase12 Inside Init");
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
			
			/*hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					MetadataStorageSuite.eventLocator);*/
			
			/*hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					MetadataStorageSuite.bookedPDLEventLocator); //TODO Simbu: XTV query
*/			
			System.out.println("Locator List Size" + MetadataStorageSuite.currLocList.size());
			currLoc = (XTVEventLocator) MetadataStorageSuite.currLocList.elementAt(0);
			
			//currLoc = MetadataStorageSuite.getBookedPDLEventLocator();
			System.out.println("currLoc " + currLoc);
			hashtable.put(
					new Integer(MetadataFilterTypes.LOCATOR),
					currLoc); //TODO Simbu: XTV query current locator
			
			hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
					MetadataStorageSuite.CATALOGUE_ID_DROID);
			
			hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
					MetadataStorageSuite.REGION_ID_DROID );

			paramArr = new int[5];
			paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
			paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
			paramArr[2] = MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS;
			paramArr[3] = MetadataPropertyType.PROPERTY_MEDIA_LIST;
			paramArr[4] = MetadataPropertyType.PROPERTY_GENRE_LIST;
			paramBag = manager.createParamBag(paramArr);
			stall(5000);
			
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

		System.out.println("MDSTestcase12 Inside Execute");
		try {
			metadataRequest = manager.createMetadataRequest(requestInfo,
					paramBag);
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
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
		ContentDRMDetails contentDrmFlags = null;
		ContentDRMDetails cmdcContentDrmFlags = null;
		System.out.println("notifyMetadataResponse(): statusEvent: "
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
					System.out.println("notifyMetadataResponse(): Size: "
									+ mdList.size());
					if (mdList.size() > 0) {
						metadataDescriptor = (MetadataDescriptor) mdList
								.elementAt(0);

						try {
							contentDrmFlags = (ContentDRMDetails) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS);
							cmdcContentDrmFlags = (ContentDRMDetails) MetadataStorageSuite.metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS);
							if (contentDrmFlags != null && cmdcContentDrmFlags !=null) {
								System.out.println(contentDrmFlags.getDRMDetails().isIPPV() + "\n" +  contentDrmFlags.getDRMDetails().isOPPV()
										 + contentDrmFlags.getDRMDetails().isSubscription() );
								if((contentDrmFlags.getDRMDetails().isIPPV() ==  cmdcContentDrmFlags.getDRMDetails().isIPPV())
										&& (contentDrmFlags.getDRMDetails().isOPPV() == cmdcContentDrmFlags.getDRMDetails().isOPPV())
										&& (contentDrmFlags.getDRMDetails().isSubscription() == cmdcContentDrmFlags.getDRMDetails().isSubscription()))
								{
									// 	TODO: Validate criteria to be checked here.
									System.out.println(" PASS");
									setResult(PASS);
								}else
								{
									setResult(FAIL);
									System.out.println(" FAIL");
								}
							}
						} catch (IllegalArgumentException e) {
							System.out.println(" IllegalArgumentException "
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
				System.out.println(" notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(FAIL);
				break;
			}
		}
		
		stall(0);
	}

	public void unInit() {

		System.out.println(" MDSTestcase12 Inside unInit");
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
