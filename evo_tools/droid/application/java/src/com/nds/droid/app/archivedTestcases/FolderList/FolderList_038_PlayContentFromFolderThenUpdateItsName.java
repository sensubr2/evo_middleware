/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name		:  Folder List 
 *  File Name           	:  FolderList_038_PlayContentFromFolderThenUpdateItsName.java
 *  Description				:  Play the content from folder then update its name
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.app.helper.EventListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/** 
* [Steps]-
* 1. Register stream state listener
* 2. Get one of non empty folder
* 3. play one content of the folder
* 4. once playback notification is received then try to update name of folder
* 5. Check the behavior  
*/
public class FolderList_038_PlayContentFromFolderThenUpdateItsName extends TestCase 
					implements StreamStateListener {

	private ContentCollectionBrowser ccBrowser;
	private ContentCollectionFilter ccFilter;
	private SortCriteria sortCriteria;
	private ContentIterator cIterator;
	private ContentIterator contentIterator;
	private ContentCollection ccFolder;
	private ContentCollection ccFolder1;
	private ContentCollectionProperty folder1Prop;
	private XTVEventLocator xtvEventLocator;
	private boolean status;
	private boolean isStreamStoppedNotificationRecieved;
	private boolean streamStarted;
	private EventListHelper eventListHelper = new EventListHelper();
	Boolean bvalue = new Boolean(false);
	final int WAIT_TIME_FOR_1_MIN = 1 * 60 * 1000;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_038_PlayContentFromFolderThenUpdateItsName init() start");

		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		
		/* Stop any stream that is running */
		try {
			StreamManager.getInstance().getStream().stop();
			stall(WAIT_TIME_FOR_1_MIN);
		} catch (StreamException e) {
			FolderListSuite.printErrorMessage(e);
		}

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_038_PlayContentFromFolderThenUpdateItsName execute() start");

		XTVEvent xtvEvent = null;
		int positionOffset = 0;
		
		/* Get the list of available folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		/* Repeating the same steps so as to get 2nd folder */
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			if(!ccFolder.isEmpty()) {
				ccFolder1 = ccFolder;
				break;
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		contentIterator = ccFolder1.getIterator();
		folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
		
		if (contentIterator.hasNext()) {
			xtvEvent = (XTVEvent) contentIterator.next();
			TestLog.info("Event name: " + xtvEvent.getName());
			xtvEventLocator = (XTVEventLocator)xtvEvent.getEventLocator();
			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				StreamManager.getInstance().playback(xtvEventLocator, positionOffset);
				stall(WAIT_TIME_FOR_1_MIN);
				status = true;
			} catch (InvalidParameterException e) {
				FolderListSuite.printErrorMessage(e);
			} catch (StreamException e) {
				FolderListSuite.printErrorMessage(e);
			}

		}
	}

	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.PLAYBACK) {
			TestLog.info("Stream state notification recieved");

			int waitForOperationCompleted = eventListHelper.performSuceesfulTune();
			stall(waitForOperationCompleted);
			try {
				folder1Prop.setProperty(ContentCollectionPropertyType.NAME, "ToTC30");
				TestLog.info("Folder New Nmae " + folder1Prop.getProperty(ContentCollectionPropertyType.NAME));
				streamStarted = true;

				StreamManager.getInstance().getStream().stop();

			} catch (IllegalArgumentException e) {
				FolderListSuite.printErrorMessage(e);
			} catch (StreamException e) {
				FolderListSuite.printErrorMessage(e);
			}
			
		} else if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted
				&& StreamType.PLAYBACK == streamType) {
			isStreamStoppedNotificationRecieved = true;
			TestLog.debug("STREAM_STOPPED : Testcase Passed");
			try {
				StreamManager.getInstance().deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				FolderListSuite.printErrorMessage(e);
				setResult(FAIL);
			}
		}
	}
	
	public void unInit() {
		TestLog.info("FolderList_038_PlayContentFromFolderThenUpdateItsName unInit() start");

		folder1Prop = null;
		ccFolder1 = null;
		xtvEventLocator = null;
		if (status && isStreamStoppedNotificationRecieved) {
			TestLog.info("FolderList_038_PlayContentFromFolderThenUpdateItsName PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_038_PlayContentFromFolderThenUpdateItsName FAIL");
			setResult(FAIL);
		}
	}


}
