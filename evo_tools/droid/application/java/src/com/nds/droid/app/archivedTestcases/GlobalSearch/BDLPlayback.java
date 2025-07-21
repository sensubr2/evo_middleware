package com.nds.droid.app.testcases.GlobalSearch;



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
 *  Project Name            :  NDS  EPG Engine DROID
 *  Task/Module Name   		:  GlobalSearch
 *  File Name               :  BDLPlayback.java
 *  Author                  :  Raghavendra / Gurpreet
 *
 *****************************************************************************
 */

import java.io.IOException;

import com.nds.core.content.Content;
import com.nds.core.content.ContentSourceType;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.globalsearch.ContentFilterConstants;
import com.nds.epg.globalsearch.DVRFilter;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.globalsearch.GlobalSearchListener;
import com.nds.epg.globalsearch.GlobalSearchManager;
import com.nds.epg.globalsearch.GlobalSearchProvider;
import com.nds.epg.globalsearch.GlobalSearchResultList;
import com.nds.epg.globalsearch.RetrievalDirection;
import com.nds.epg.globalsearch.SearchFields;
import com.nds.epg.globalsearch.SearchResultItem;
import com.nds.epg.globalsearch.SearchStatus;
import com.nds.epg.globalsearch.SortCriteria;
import com.nds.epg.si.event.GroupContent;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.xtvsi.RecordReasonCode;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.globalsearch.SearchFilter;


/**********************************************************************************************************
 * TestCase to validate the booked BDL event is displayed in GSA planner
 * 1) set following filters:                                                                              *
 *    SearchField, source , search language ,max results , time limit , search string  , SortCriteria.    *
 * 2) start global search to search from source SourceType.RECORDED.                                      *             
 * 3) check for search complete notification received.                                                    *
 * 4) if SearchStatus.COMPLETED notification received retrieve the first page,                            *
 *               wait for onGlobalSearchRetrieval.                                                        *
 * 5) on search retrieve success get search Result list.                                                  *                       
 * 6) if results is more than 0 , from result list  get a source of the result, 			        	  *	
 *     compare with  source type what we have passed to filter                                            *
 *     else pass test case.                                                                               *   
 * 7) if source is  matching then test case is pass.	                                                  *                                                                                  *
 *                                                                                                        *
 * ********************************************************************************************************/




public class BDLPlayback  extends TestCase implements StreamStateListener {

	GlobalSearchFilter gsFilter = null;

	SortCriteria sortCriteria = null;

	GlobalSearchProvider gsProvider = null;

	GlobalSearchManager gsManager = null;

	GlobalSearchResultList gsResult = null;


	private String searchString;

	private int source;

	private int searchField;

	private TestCaseParam tcp;

	private boolean recordedResult;

	private SearchResultItem gsResultsOne;

	private int sourceOfResults;

	private boolean status = false;

	private int sortOrder;

	private int sortType;

	private boolean retrieveInitiated = false;

	private String language;

	private Content content;

	private String regionID;

	private StreamManager streamManager;

	private boolean streamStarted;



	public boolean init(String sequenceId, TestCaseParam param) {
		droidWait();
		TestLog
		.info("BDLPlayback : block :init() started");
		streamManager = StreamManager.getInstance();

		if (BDLBookingRecording.xtvFirstEventLocator != null) {
			try {
		streamManager.registerListener(
		StreamListener.STREAM_STATE_LISTENER, this);
	TestLog.info("Listenr regitered");
		streamManager.playback(BDLBookingRecording.xtvFirstEventLocator,
		0);

		stall(15 * 1000);
		status = true;
		} catch (InvalidParameterException e) {
			System.out.println("Raghu BDLPlayback.init()::Excpetion");
			
		TestLog
		.info("BDLPlayback InvalidParameterException while play back ");
		e.printStackTrace();
		} catch (StreamException e) {
		TestLog
		.info("BDLPlayback StreamException while play back "
		+ e.getMessageId());
		e.printStackTrace();
		}
		} else {
		TestLog
		.info("BDLPlayback : block :init() no result from GSA");

		}
		TestLog
		.info("BDLPlayback : block :init() end");
		return status;

	}

	public void execute() {
		TestLog
		.info("BDLPlayback : block :Execute() start");
		if (streamStarted) {
		TestLog
		.info("BDLPlayback : block :Execute() Test case pass");
		setResult(PASS);
		} else {
		TestLog
		.info("BDLPlayback : block :Execute() Test case fail");
		setResult(FAIL);
		}



		TestLog
		.info("BDLPlayback : block :Excute() end");
		}
		
	public void unInit() {
		try {
			streamManager.deRegisterListener(
			StreamListener.STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
			TestLog
			.info("InvalidParameterException while de-registering listner");
			}

			  streamManager=null;
	}
	public void droidWait()
	{
		stall(15000);
	}
	
	public void streamStateChanged(int streamType, int newState) {

		TestLog.debug("Callback for streamstateChanged");
		TestLog.debug("StreamType : " + streamType + "and NewState : "
				+ newState);

		if ((newState == StreamStateListener.STREAM_STARTED) && !streamStarted
				&& StreamType.PLAYBACK == streamType) {

			streamStarted = true;
			TestLog.debug("STREAM_STARTED callBack : TestCase  Pass ");

			stall(0);

		}else {
			TestLog.debug("No STREAM_STARTED callBack : TestCase Fail");

		}
		

	}

}

