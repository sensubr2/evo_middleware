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
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTDrmVod
 *  File Name               :   DRMVOD_010_drmDetailsForContent.java
 *  Author                  :   Mnajunath B
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.Locator;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultItem;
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
import com.nds.epg.metadata.ContentDRMDetails;
import java.util.Hashtable;
import com.nds.core.Environment;
import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.epg.xtvsi.IPEvent;

/**
 * 
 *
 *
 *
 *
 *
 *
 *
 *
 *
 */
public class DRMVOD_010_drmDetailsForContent extends TestCase implements TimerListener, MetadataRequestListener
{
	private String 				className = "DRMVOD_010_drmDetailsForContent: ";
	private boolean 			resultStatus;
	private boolean 			mdmStatus;
	private TimerManager  		timerManager;
	private int 				caSysIdValue;
	private MetadataManager 	manager;
	private RequestInfo 		requestInfo;
	private Hashtable 			hashtable;
	private int[] 				paramArr = new int[1];
	private ParamBag 			paramBag;
	private MetadataRequest 	metadataRequest;
	private MetadataDescriptor 	metadataDescriptor;
	public static String 		catlougeIDValue;
	public static String 		classificationIDValue;
	public static boolean 		mdmCBRecieved;
	private int 				count = 0;
	private Locator    		    currLocator = null;

	GlobalSearchResultList gsaResult = OTTDrmVodSuite.gsaResult;

	private static final int START_METADATA_QUERY = 1;
	private static final int GET_DRM_DETAILS      = 2;
	private int nextStatus = START_METADATA_QUERY;

	public boolean init(String sequenceId, TestCaseParam param)
	{
		boolean status = false;
		
		TestLog.info(className + "Inside init()");
		TestLog.info(className + "gsaResult : " + gsaResult.size());
		
		try
		{
			timerManager = new TimerManager();
			
			timerManager.registerTimerListener(this);
			TestLog.info(className + "Registered TimerManager");

			stall(OTTDrmVodSuite.STALL_60_SECS);
			timerManager.setWaitTime(OTTDrmVodSuite.STALL_2_SECS);
			
			status = true;
		}
		catch (InvalidParameterException e)
		{
			TestLog.info(className + "!!!!! InvalidParameterException:" + e.getMessageId());
		} 

		return status;
	}
	
	public void waitTimeComplete() 
	{
		SearchResultItem  gsResult = null;
		Content           content  = null; 
		IPEvent           ipEvent  = null;
		ContentDRMDetails contentDrmDetails   = null;
		
		switch(nextStatus)
		{
			case START_METADATA_QUERY:

				if(count < gsaResult.size())
				{
					TestLog.info(className + "START_METADATA_QUERY: count:" +count);
					gsResult = (SearchResultItem) gsaResult.elementAt(count);
					content  = (Content)gsResult.getContent();
				
					if (content.getSource() == ContentSourceType.TYPE_VOD) 
					{
						ipEvent = (IPEvent) content;
						currLocator = ipEvent.getEventLocator();
						nextStatus = GET_DRM_DETAILS;
						
						doMdmQueryForOfferId(currLocator);
					}
					count++;
					timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
				}
				else
					stall(0);
			break;

			case GET_DRM_DETAILS:
				if(mdmStatus)
				{
					try 
					{
						contentDrmDetails = null;
						mdmStatus = false;
						contentDrmDetails = (ContentDRMDetails) metadataDescriptor.getProperty(MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS);
					} 
					catch (IllegalArgumentException e)
					{
						TestLog.info(className + "GET_DRM_DETAILS: !!!!! IllegalArgumentException " + e.getMessage());
					} 
					catch (MetadataException e)
					{
						TestLog.info(className + "GET_DRM_DETAILS: !!!!! MetadataException " + e.getMessageId());
					}

					if(contentDrmDetails != null)
					{
						resultStatus = true;
						timerManager.setWaitTime(OTTDrmVodSuite.STALL_2_SECS);
						nextStatus = START_METADATA_QUERY;

						TestLog.info("-----------------------------------------------------------------------------");
						TestLog.info(className + "hasFECM 		: " + contentDrmDetails.getOfferEndDateTime());
						TestLog.info(className + "CurrencySymbol	: " + contentDrmDetails.getDRMDetails().getCurrencySymbol());
						TestLog.info(className + "Price			: " + contentDrmDetails.getDRMDetails().getPrice());
						TestLog.info(className + "RentalDuration	: " + contentDrmDetails.getDRMDetails().getRentalDuration());
						TestLog.info(className + "isFree			: " + contentDrmDetails.getDRMDetails().isFree());
						TestLog.info(className + "isIPPV			: " + contentDrmDetails.getDRMDetails().isIPPV());
						TestLog.info(className + "isISU			: " + contentDrmDetails.getDRMDetails().isISU());
						TestLog.info(className + "isOPPV			: " + contentDrmDetails.getDRMDetails().isOPPV());
						TestLog.info(className + "isSubscription	: " + contentDrmDetails.getDRMDetails().isSubscription());
						TestLog.info("-----------------------------------------------------------------------------");
					}
					else
					{
						//stall(0);
						//resultStatus = false;
						timerManager.setWaitTime(OTTDrmVodSuite.STALL_2_SECS);
					}
				}
				else
				{
					//resultStatus = false;
					timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
				}
			break;
		} 
	}

	public void execute() 
	{
		TestLog.info(className + "Inside execute()");

		if (resultStatus)
		{
            TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
            setResult(PASS);
        }
        else
        {
            TestLog.info(className + "<<<<< TESTCASE FAILED >>>>>");
            setResult(FAIL);
        }
	}

	public void unInit() 
	{
		TestLog.info(className + "Inside Uninit()");

		try
		{
			timerManager.deRegisterTimerListener(this);
			metadataRequest.destroy();
		}
		catch(MetadataException e)
		{	
			TestLog.info(className + "destroyMetadataQuery: !!!!! MetadataException:" +e.getMessage(e.getMessageId()));
		}

		timerManager = null;
		manager = null;
		requestInfo = null;
		hashtable = null;
		paramBag = null;
		metadataRequest = null;
		metadataDescriptor = null;
		currLocator = null;
		gsaResult = null;
	}

	public void doMdmQueryForOfferId(Locator locator)
	{
		TestLog.info(className + "doMdmQueryForOfferId: MDM query is started to get OfferId");
		
		caSysIdValue = Environment.getCASystemId();
		TestLog.info(className + "doMdmQueryForOfferId: caSysIdValue:" +caSysIdValue);
		
		try 
		{
			manager = MetadataManager.getInstance();
			requestInfo = manager.createRequestInfo();
			hashtable = new Hashtable();
			
			hashtable.put(new Integer(MetadataFilterTypes.LOCATOR), locator);
			hashtable.put(new Integer(MetadataFilterTypes.CA_SYSTEM_ID), new Long(caSysIdValue));
			
			/* requesting the rich metadata Base offer type */
			paramArr[0] = MetadataPropertyType.PROPERTY_CONTENT_DRM_FLAGS;
			paramBag = manager.createParamBag(paramArr);
			
			/* setting for Content List response type */
			//requestInfo.setRequestData(RequestInfo.CONTENT_OFFER_PROPERTY, hashtable);
			requestInfo.setRequestData(RequestInfo.CONTENT_DETAIL, hashtable);
			
			/* creating metadata request */
			metadataRequest = manager.createMetadataRequest(requestInfo, paramBag);
			mdmStatus = false;
			
			/* Registering Metadata Request Listener */
			metadataRequest.registerMetadataRequestListener(this);
			metadataRequest.send();
			
			TestLog.info(className + "doMdmQueryForOfferId: MDM query send successfully");

		} 
		catch (IllegalArgumentException e)
		{
			TestLog.info(className + "doMdmQueryForOfferId: !!!!! IllegalArgumentException:" + e.getMessage());
		} 
		catch (MetadataException e) 
		{
			TestLog.info(className + "doMdmQueryForOfferId: !!!!! MetadataException:" + e.getMessage());
		}
	}

	public void notifyMetadataResponse(MetadataResponseEvent statusEvent)
	{
		TestLog.info(className + "***** MDM_RESPONSE: notifyMetadataResponse recieved *****");

		MetadataRequestStatus  reqStatus = null;
		MetadataDescriptorList mdList    = null;

		if (statusEvent != null)
		{
			reqStatus = statusEvent.getRequestStatus();
		}
		else
		{
			TestLog.info(className + "notifyMetadataResponse: !!!!!!! NULL statusEvent");
		}

		if(reqStatus != null)
		{
			TestLog.info(className + "notifyMetadataResponse: reqStatus:" + reqStatus.getStatus());
			switch (reqStatus.getStatus())
			{
				case MetadataRequestStatus.SUCCESS:

					mdList = statusEvent.getDescriptorList();
					if(null == mdList)
					{
						TestLog.info(className + "notifyMetadataResponse: !!!!! NULL mdList");
						break;
					}

					TestLog.info(className + "notifyMetadataResponse: mdList.size():" + mdList.size());

					if (mdList.size() <= 0)
					{
						TestLog.info(className + "notifyMetadataResponse: !!!!! No MDM results");
						break;
					}

					metadataDescriptor = (MetadataDescriptor) mdList.elementAt(0);
					mdmStatus = true;
					
				break;
				
				case MetadataRequestStatus.TIMEDOUT:
				case MetadataRequestStatus.PARTIAL:
				case MetadataRequestStatus.FAILURE:
					TestLog.info(className + "notifyMetadataResponse: !!!!! status:" + reqStatus.getStatus());
				break;
			}
		}
		else
		{
			TestLog.info(className + "notifyMetadataResponse: !!!!! NULL reqStatus (or) mdList");
		}
	}
}

