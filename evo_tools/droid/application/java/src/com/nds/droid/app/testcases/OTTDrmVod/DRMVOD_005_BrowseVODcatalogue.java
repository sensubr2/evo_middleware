/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Limited.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC DROID
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTTDrmVod
 *  File Name               :   DRMVOD_005_BrowseVODcatalogue.java
 *  Author                  :   MANJUNATH
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmVod;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.app.testcases.OTTDrmVod.DRMVOD_gsaSearch;
import com.nds.droid.app.testcases.OTTDrmVod.DRMVOD_metadataHelper;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.core.content.ContentOriginType;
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
 */
public class DRMVOD_005_BrowseVODcatalogue extends TestCase implements TimerListener
{
	private TimerManager  			timerManager;
	private String 					className 	= "DRMVOD_005_BrowseVODcatalogue: ";
	private GlobalSearchResultList 	gsaResult;
	boolean 			   			retStatus 	= false;
	private SearchResultItem 	   	gsResult 	= null;
	
	private DRMVOD_gsaSearch  	  	drmVod_gsaSearch 	   = new DRMVOD_gsaSearch();
	private DRMVOD_metadataHelper 	drmVod_metadataHelper  = new DRMVOD_metadataHelper();

	private static final int DO_MDM_CATALOGUE_ID 	 = 1;
	private static final int DO_MDM_CLASSIFICATON_ID = 2;
	private static final int DO_GSA 				 = 3;
	private static final int GET_GSA_RESULT 		 = 4;
	private static final int FINISH 			     = 5;
	private int nextStatus = DO_MDM_CATALOGUE_ID;
	
	public boolean init(String sequenceId, TestCaseParam param)
	{
		boolean status = false;
		TestLog.info(className + "Inside Init()");
		
		try 
		{
			timerManager = new TimerManager();
			timerManager.registerTimerListener(this);
			
			stall(OTTDrmVodSuite.STALL_2_MINS);
			timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			status = true;
		} 
		catch (InvalidParameterException e1)
		{
			TestLog.info(className + "!!!!! InvalidParameterException: " + e1.getMessageId());
		}
		
		return status;
	}

	public void waitTimeComplete() 
	{
		switch(nextStatus)
		{
			/* get catalogue-id from MDM query */
			case DO_MDM_CATALOGUE_ID: 
				drmVod_metadataHelper.doMdmQueryForCatalogueId();
				nextStatus = DO_MDM_CLASSIFICATON_ID;
				stall(OTTDrmVodSuite.STALL_2_MINS);
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;
			
			/* get classification-id from MDM query */
			case DO_MDM_CLASSIFICATON_ID: 
				if(DRMVOD_metadataHelper.mdmCBRecieved)
				{
					drmVod_metadataHelper.doMdmQueryForClassificationId();
					nextStatus = DO_GSA;
					stall(OTTDrmVodSuite.STALL_2_MINS);
				}
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			/* do GSA search to get VOD assets */
			case DO_GSA: 
				if(DRMVOD_metadataHelper.mdmCBRecieved)
				{
					if(drmVod_gsaSearch.doGsaSearch())
					{
						nextStatus = GET_GSA_RESULT;
						stall(OTTDrmVodSuite.STALL_2_MINS);
					}
				}
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			case GET_GSA_RESULT:
				gsaResult = drmVod_gsaSearch.getGsaResultList();
				if(gsaResult != null)
				{
					printGsaResults();
					nextStatus = FINISH;
				}
				timerManager.setWaitTime(OTTDrmVodSuite.STALL_30_SECS);
			break;

			case FINISH:
				stall(0);
			break;
		}
	}

	public void execute()
	{
		drmVod_gsaSearch.stopGSA();
		stall(OTTDrmVodSuite.STALL_30_SECS);
	}
	    
	public void unInit() 
	{
		boolean gsaClosed = DRMVOD_gsaSearch.isGsaClosed;
		
		if(gsaClosed && retStatus)
		{
            TestLog.info(className + "<<<<< TESTCASE PASSED >>>>>");
            setResult(PASS);
        }
        else
        {
            TestLog.info(className + "<<<<< TESTCASE FAILED >>>>>, gsaClosed:" +gsaClosed+ " retStatus:" +retStatus);
            setResult(FAIL);
        }

		timerManager.deRegisterTimerListener(this);
		drmVod_gsaSearch = null;
		drmVod_metadataHelper = null;
		gsaResult = null;
		gsResult  = null;
		timerManager = null;
		className = null;
	}

	private void printGsaResults()
	{
		int      count = 0;
		IPEvent  contentDetail;

		retStatus = true;
	
		for(count = 0; count < gsaResult.size(); count++)
		{
			TestLog.info(className + "------> doMdmQueryForContentDetails <------ count:" +count);
			gsResult = (SearchResultItem) gsaResult.elementAt(count);
		
			TestLog.info(className + "getOrigin		  	: " +gsResult.getContent().getOrigin());
			TestLog.info(className + "getSource		  	: " +gsResult.getContent().getSource());
			TestLog.info(className + "getAttributes	  	: " +gsResult.getAttributes());
			TestLog.info(className + "getRelevancyScore 	: " +gsResult.getRelevancyScore());
			TestLog.info(className + "isCollapsed		  	: " +gsResult.isCollapsed());
			//TestLog.info(className + "getCollapsedTitle :" +gsResult.getCollapsedInfo().getCollapsedTitle());
			//TestLog.info(className + "getCollapseId	  :" +gsResult.getCollapsedInfo().getCollapseId());

			if( (gsResult.getContent().getOrigin() != ContentOriginType.REMOTE_NETWORK) ||
				(gsResult.getContent().getSource() != ContentSourceType.TYPE_VOD) )
			{
				TestLog.info(className + "!!!!! FAILED");
				retStatus = false;
			}
			else
			{
				contentDetail  = (IPEvent)gsResult.getContent();

				TestLog.info(className + "getEventName		: " +contentDetail.getEventName());
				TestLog.info(className + "getAssetID			: " +contentDetail.getAssetID());
				TestLog.info(className + "getEventCatalogID 	: " +contentDetail.getEventCatalogID());
				TestLog.info(className + "getEventCatalogID	: " +contentDetail.getEventContentType());
				TestLog.info(className + "getEventProgramID	: " +contentDetail.getEventProgramID());
				TestLog.info(className + "getEventURL			: " +contentDetail.getEventURL());
				TestLog.info(className + "getEventCategory	: " +contentDetail.getEventCategory());
				TestLog.info(className + "getEventContent		: " +contentDetail.getEventContent());
				TestLog.info(className + "getEventDescription	: " +contentDetail.getEventDescription());
				TestLog.info(className + "getEventDuration	: " +contentDetail.getEventDuration());
				TestLog.info(className + "getEventLocator		: " +contentDetail.getEventLocator());
				TestLog.info(className + "getEventStartTime	: " +contentDetail.getEventStartTime());
			}
		}
	}
}

