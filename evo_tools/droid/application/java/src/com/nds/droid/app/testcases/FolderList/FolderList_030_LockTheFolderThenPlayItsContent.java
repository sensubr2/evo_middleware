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
 *  File Name           	:  FolderList_030_LockTheFolderThenPlayItsContent.java
 *  Description				:  Lock the folder then play its contents
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.stream.StreamException;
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
import com.nds.epg.stream.StreamManager;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventLocator;

/** 
 * [Steps]-
 * 1. Register stream state listener
 * 2. Get folder which is not empty
 * 3. then play the content of folder  
 */
public class FolderList_030_LockTheFolderThenPlayItsContent extends TestCase implements StreamStateListener {
	
	private ContentCollectionBrowser ccBrowser;
	private ContentCollectionFilter ccFilter;
	private SortCriteria sortCriteria;
	private ContentIterator cIterator;
	private ContentCollection ccFolder;
	private StreamManager strMgr;
	private ContentCollection ccFolder1;
	private ContentCollectionProperty folder1Prop;
	private XTVEventLocator xtvEventLoc;
	private boolean status;
	private boolean isStreamStoppedNotificationRecieved;
	private boolean streamStarted;
	private ContentIterator contentIterator;
	private EventListHelper eventListHelper = new EventListHelper();
	Boolean bvalue = new Boolean(true);
	final int WAIT_TIME_FOR_2_MIN = 2 * 60 * 1000;
	final int WAIT_TIME_FOR_1_MIN = 1 * 60 * 1000;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_030_LockTheFolderThenPlayItsContent init() start");
		
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		strMgr = StreamManager.getInstance();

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
		TestLog.info("FolderList_030_LockTheFolderThenPlayItsContent execute() start");
		
		int positionOffset = 0;
		
		try {
			/* Get the list of available folders */
			ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
			sortCriteria = ccFilter.getSortCriteria();
			sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
			ccFilter.setSortCriteria(sortCriteria);
		} catch(IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			try {
				ccFolder = (ContentCollection) cIterator.next();
				if(!ccFolder.isEmpty()) {
					ccFolder1 = ccFolder;
					TestLog.info("Got folder1");
					break;
				}
			} catch(NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		try {
			folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
		} catch(IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
		TestLog.info("checking content in folder1 : " + ccFolder1.isEmpty());

		TestLog.info("getting iterator: childCount " + ccFolder1.getChildCount());
		contentIterator = ccFolder1.getIterator();

		while (contentIterator.hasNext()) {
			try {
				TestLog.info("got iterator: childCount " + ccFolder1.getChildCount());
				XTVEvent xtvEvent = (XTVEvent) contentIterator.next();
				TestLog.info("Event name: " + xtvEvent.getName());
				xtvEventLoc = (XTVEventLocator)xtvEvent.getEventLocator();

				TestLog.info("xtvEventLoc ID:  " + xtvEventLoc.getXTVEventId());
				
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				strMgr.playback(xtvEventLoc, positionOffset);
				stall(WAIT_TIME_FOR_2_MIN);
				status = true;
				break;
			} catch (Exception e) {
				FolderListSuite.printErrorMessage(e);
			} 
		}
	}
	
	public void streamStateChanged(int streamType, int newState) {
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : " + newState);

		if (newState == StreamStateListener.STREAM_STARTED && !streamStarted
				&& streamType == StreamType.PLAYBACK) {
			streamStarted = true;
			TestLog.info("Stream state notification received");
			TestLog.info("Tune to channel");
			int waitForOperationCompleted = eventListHelper
					.performSuceesfulTune();
			stall(waitForOperationCompleted);
			try {
				StreamManager.getInstance().getStream().stop();
			} catch (StreamException e) {
				FolderListSuite.printErrorMessage(e);
			}
			stall(EventListHelper.WAIT_FOR_CHANGE);
		} else if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted
				&& StreamType.PLAYBACK == streamType) {
			isStreamStoppedNotificationRecieved = true;
			TestLog.info("STREAM_STOPPED : Testcase Passed");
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
		TestLog.info("FolderList_030_LockTheFolderThenPlayItsContent unInit() start");

		folder1Prop = null;
		ccFolder1 = null;
		contentIterator = null;

		if (status && isStreamStoppedNotificationRecieved) {
			TestLog.info("FolderList_030_LockTheFolderThenPlayItsContent PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_030_LockTheFolderThenPlayItsContent FAIl");
			setResult(FAIL);
		}
	}
}
