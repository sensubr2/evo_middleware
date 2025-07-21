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
 *  File Name               :   MDSTestcase17.java
 *  Author                  :   Simbu
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.MetadataStorage;

import java.util.Hashtable;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.metadata.BaseContent;
import com.nds.epg.metadata.ContentDRMDetails;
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
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.XTVEventListener;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.xtvsi.XTVEventNotificationType;
import com.nds.epg.xtvsi.XTVManager;

// Testcase to validate the metadata request and response for valid filters
// passed corrresponding to the request type RequestInfo.CONTENT_DETAIL and fetching
// Keyword list property.

// Sequence Description:
// Filter Types and values to be read from the xml file.
// ParamBag with different params to be created and set with MetadataRequest object.
// Set the listener and request for metadata.
// Wait for response.
//Once response come fetch and print the corresponding metadata contained in the response.
public class MetadataStorage_018_DeleteAsset extends TestCase implements MetadataRequestListener, XTVEventListener {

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
	
	private  XTVManager xtvMgr;
	XTVEventLocator currLoc;

	public boolean init(String sequenceId, TestCaseParam param) {

		System.out.println("MDSTestcase18 Inside Init");
		
			//manager = MetadataManager.getInstance();
			xtvMgr = XTVManager.getInstance();
			currLoc = MetadataStorageSuite.getDownloadedPDLEventLocator();
			if(currLoc == null)
				return false;
			//requestInfo = manager.createRequestInfo();
			//hashtable = new Hashtable();
			
			try {
				RecordHelper recordHelper = new RecordHelper();
				recordHelper.registerRecordListener(null, this);
			} catch (InvalidParameterException e) {
				// TODO Auto-generated catch block
				System.out.println("InvalidParameterException" + e.getMessage());
			}
			
			try {
				xtvMgr.cancelXTVEvent(currLoc, CancelOption.DELETE);
				stall(60000);
			} catch (InvalidParameterException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			} catch (BookingException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			}
			
			
		return true;
	}

	public void execute() {

		System.out.println("MDSTestcase18 Inside Execute");
		stall(10000);
		
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent) {
		MetadataRequestStatus reqStatus = null;
		MetadataDescriptorList mdList = null;
		 BaseContent basecontent = null;
		 System.out.println("Delete Asset : notifyMetadataResponse(): statusEvent: "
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
						System.out.println("metadataDescriptor" + metadataDescriptor);
						if(metadataDescriptor != null)
						{

						try {
							
							basecontent = (BaseContent) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_BASE_CONTENT);
							if(basecontent !=null)
							MetadataStorageSuite.printBaseContent(basecontent);
							
							
							ContentDRMDetails drmDetails = (ContentDRMDetails)metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS);
							if(drmDetails != null)
							MetadataStorageSuite.printContentDRMFlags(drmDetails);
							
							MetadataList creditList = (MetadataList) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_CREDIT_LIST);
							if(creditList != null)
							MetadataStorageSuite.printCreditList(creditList);
							
							
							MetadataList genreList = (MetadataList) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_GENRE_LIST);
							if(genreList !=null)
							MetadataStorageSuite.printGenreList(genreList);
							
							MetadataList awardInfoList = (MetadataList) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_AWARD_INFO_LIST);
							if(awardInfoList != null)
							MetadataStorageSuite.printAwardInfoList(awardInfoList);
							
							MetadataList mediaList = (MetadataList) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_MEDIA_LIST);
							if(mediaList != null)
							MetadataStorageSuite.printAndGetImageListStatus(mediaList);
							
							MetadataList subtitleLangList = (MetadataList) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST);
							if(subtitleLangList != null)
							MetadataStorageSuite.printSubtitleLangList(subtitleLangList);
							
							MetadataList keyWordList = (MetadataList) metadataDescriptor
							.getProperty(MetadataPropertyType.PROPERTY_KEYWORD_LIST);
							if(keyWordList != null)
							MetadataStorageSuite.printKeywordList(keyWordList);
							
							setResult(FAIL);
							
						} catch (IllegalArgumentException e) {
							System.out.println(" IllegalArgumentException "
											+ e.getMessage());
							setResult(PASS);
						} catch (MetadataException e) {
							System.out.println(" MetadataException "
									+ e.getMessageId());
							setResult(PASS);
						}
						}
					}
				}
				break;
			case MetadataRequestStatus.TIMEDOUT:
			case MetadataRequestStatus.PARTIAL:
			case MetadataRequestStatus.FAILURE:
				System.out.println(" notifyMetadataResponse(): status: "
								+ reqStatus.getStatus());
				setResult(PASS);
				break;
			}
		}
		
		stall(0);
	}

	public void unInit() {

		System.out.println(" MDSTestcase18 Inside unInit");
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
	
	public void xtvEventNotification(EventLocator eventLocator, int type,
			int eventPropertyType) {
		
		
		System.out.println("Got xtvEventNotification  : ");
		System.out.println("Notification Locator : "+ eventLocator);
		System.out.println("Original Locator : "+currLoc);
				
		 if(type == XTVEventNotificationType.BOOKED){
			 System.out.println("BOOKED  : ");
			 //currLocList.addElement(eventLocator);
			 
			 //System.out.println("BOOKED  : ");
		 }
		 else if(type == XTVEventNotificationType.CANCELED){
			 
			 	manager = MetadataManager.getInstance();
				xtvMgr = XTVManager.getInstance();
				requestInfo = manager.createRequestInfo();
				hashtable = new Hashtable();
				
					
				
				System.out.println("currLoc " + currLoc);
				hashtable.put(
						new Integer(MetadataFilterTypes.LOCATOR),
						eventLocator);
				
				hashtable.put(new Integer(MetadataFilterTypes.TYPE_CATALOGUE_ID),
						MetadataStorageSuite.CATALOGUE_ID_DROID);
				
				hashtable.put(new Integer(MetadataFilterTypes.REGION_ID),
						MetadataStorageSuite.REGION_ID_DROID );
				
				paramArr = new int[13];
				paramArr[0] = MetadataPropertyType.PROPERTY_BASE_CONTENT;
				paramArr[1] = MetadataPropertyType.PROPERTY_CREDIT_LIST;
				paramArr[2] = MetadataPropertyType.PROPERTY_SYNOPSIS;
				paramArr[3] = MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS;
				paramArr[4] = MetadataPropertyType.PROPERTY_MEDIA_LIST;
				paramArr[5] = MetadataPropertyType.PROPERTY_GENRE_LIST;
				paramArr[6] = MetadataPropertyType.PROPERTY_WEBKEY_LIST;
				paramArr[7] = MetadataPropertyType.PROPERTY_AUDIO_LANG_LIST;
				paramArr[8] = MetadataPropertyType.PROPERTY_SUBTITLE_LANGUAGE_LIST;
				paramArr[9] = MetadataPropertyType.PROPERTY_CRITICS_REVIEW_LIST;
				paramArr[10] = MetadataPropertyType.PROPERTY_AWARD_INFO_LIST;
				paramArr[11] = MetadataPropertyType.PROPERTY_MARKETING_MESSAGE;
				paramArr[12] = MetadataPropertyType.PROPERTY_KEYWORD_LIST;
				
				try {
					paramBag = manager.createParamBag(paramArr);
				} catch (IllegalArgumentException e) {
					// TODO Auto-generated catch block
					e.printStackTrace();
				} catch (MetadataException e) {
					// TODO Auto-generated catch block
					e.printStackTrace();
				}
				
				requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
				
				try {
					metadataRequest = manager.createMetadataRequest(requestInfo,
							paramBag);
				} catch (IllegalArgumentException e) {
					// TODO Auto-generated catch block
					e.printStackTrace();
				} catch (MetadataException e) {
					// TODO Auto-generated catch block
					e.printStackTrace();
				}
			
				metadataRequest.registerMetadataRequestListener(this);
				
				try {
					metadataRequest.send();
					setResult(FAIL);
				} catch (MetadataException e) {
					// TODO Auto-generated catch block
					e.printStackTrace();
					setResult(PASS);
				}
				stall(5000);
				
			 
		 }
		 else if(type == XTVEventNotificationType.UPDATED){
			 System.out.println("The above Event booking was UPDATED");
		 
		 }
		 
		
	}
}
