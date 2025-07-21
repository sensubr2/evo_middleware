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
 *  File Name           	:  FolderList_034_PlayTheContentThenLockTheFolder.java
 *  Description				:  Play content from folder then lock the folder
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;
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
 * 1. Get a non empty folder and one of its content
 * 2. play the content of the folder
 * 3. then lock the folder and check the behavior 
 */

public class FolderList_034_PlayTheContentThenLockTheFolder extends TestCase 
						implements StreamStateListener {

	ContentCollectionBrowser ccBrowser;
	ContentCollectionProperty ccProperty;
	ContentCollectionFilter ccFilter;
	SortCriteria sortCriteria;
	ContentIterator cIterator;
	ContentIterator contentIterator;
	ContentCollection ccFolder;
	ContentCollection ccFolder1;
	ContentCollectionProperty folder1Prop;
	XTVEventLocator xtvEventLocator;
	boolean status;
	boolean isStreamStoppedNotificationRecieved;
	boolean streamStarted;
	Boolean bvalue = new Boolean(false);
	Boolean bvalue1 = new Boolean(true);
	final int WAIT_TIME_FOR_1_MIN = 60 * 1000;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_034_PlayTheContentThenLockTheFolder init() start");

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
		XTVEvent xtvEvent = null;
		
		TestLog.info("FolderList_034_PlayTheContentThenLockTheFolder execute() start");

		int positionOffset = 0;
		
		try {
			/* Get the list of available folders */
			ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
			sortCriteria = ccFilter.getSortCriteria();
			sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			ccFilter.setSortCriteria(sortCriteria);
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		/* Repeating the same steps so as to get 2nd folder */
		while(cIterator.hasNext()) {
			try {
				ccFolder = (ContentCollection) cIterator.next();
				if(!ccFolder.isEmpty()) {
					ccFolder1 = ccFolder;
					ccProperty = ccFolder.getCollectionProperty();
					TestLog.info("Name of folder" + 
							ccProperty.getProperty(ContentCollectionPropertyType.NAME));
					break;
				}
			} catch (NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		contentIterator = ccFolder1.getIterator();
		TestLog.info("child count in folder: " + ccFolder1.getChildCount());
		try {
			folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
			TestLog.info("Folder Lock is disabled");
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		if (contentIterator.hasNext()) {
			xtvEvent = (XTVEvent) contentIterator.next();
			TestLog.info("Event name: " + xtvEvent.getName());
			xtvEventLocator = (XTVEventLocator)xtvEvent.getEventLocator();
			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				StreamManager.getInstance().playback(xtvEventLocator, positionOffset);
				TestLog.info("Playback event from the foder");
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
			streamStarted = true;
			TestLog.info("Stream state notification recieved");
			folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue1);
			TestLog.info("Folder Lock status " + folder1Prop.getProperty(ContentCollectionPropertyType.LOCK_ENABLED));
			try {
				StreamManager.getInstance().getStream().stop();
			} catch (StreamException e) {
				FolderListSuite.printErrorMessage(e);
			}
			status = true;
		} else if ((newState == StreamStateListener.STREAM_STOPPED) && streamStarted
				&& StreamType.PLAYBACK == streamType) {
			isStreamStoppedNotificationRecieved = true;
			TestLog.info("STREAM_STOPPED : Testcase Passed");
			try {
				StreamManager.getInstance().deRegisterListener(
						StreamListener.STREAM_STATE_LISTENER, this);
			} catch (InvalidParameterException e) {
				FolderListSuite.printErrorMessage(e);
			}
		}

	}
	
	public void unInit() {
		TestLog.info("FolderList_034_PlayTheContentThenLockTheFolder unInit() start");

		folder1Prop = null;
		ccFolder1 = null;
		xtvEventLocator = null;
		
		if (status && isStreamStoppedNotificationRecieved) {
			TestLog.info("FolderList_034_PlayTheContentThenLockTheFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_034_PlayTheContentThenLockTheFolder FAIL");
			setResult(FAIL);
		}
	}

}
