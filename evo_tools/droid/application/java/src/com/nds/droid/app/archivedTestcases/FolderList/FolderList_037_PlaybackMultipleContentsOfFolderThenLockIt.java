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
 *  File Name           	:  FolderList_037_PlaybackMultipleContentsOfFolderThenLockIt.java
 *  Description				:  Playback multiple contents of folder then lock
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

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
import com.nds.epg.xtvsi.rcm.ConflictInfo;
import com.nds.epg.xtvsi.rcm.ConflictListenerEx;
import com.nds.epg.xtvsi.rcm.ResourceConflictManager;

/** 
* [Steps]-
* 1. Register stream state listener
* 2. Get one non empty folder
* 3. play one content of the folder
* 4. once playback notification is received then try to play other content
* 5. again on receiving stream started notification Lock the folder  
*/
/* NOTE: For this project only one stream is supported so, this is not a valid scenario */
public class FolderList_037_PlaybackMultipleContentsOfFolderThenLockIt extends TestCase 
										implements StreamStateListener, ConflictListenerEx{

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
	private boolean secondStatus;
	private boolean isStreamStateNotificationRecieved;
	private EventListHelper eventListHelper = new EventListHelper();
	private int positionOffset = 0;
	public ResourceConflictManager resourceConflictManager = ResourceConflictManager.getInstance();
	Boolean bvalue = new Boolean(true);
	Boolean bvalue1 = new Boolean(false);
	final int WAIT_TIME_FOR_1_MIN = 1 * 60 * 1000;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_037_PlaybackMultipleContentsOfFolderThenLockIt init() start");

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
		TestLog.info("FolderList_037_PlaybackMultipleContentsOfFolderThenLockIt execute() start");
		
		try {
			/* Get the list of available folders */
			ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
			sortCriteria = ccFilter.getSortCriteria();
			sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
			ccFilter.setSortCriteria(sortCriteria);
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			try {
				/* Get non empty folder */
				ccFolder = (ContentCollection) cIterator.next();
				if(!ccFolder.isEmpty()) {
					ccFolder1 = ccFolder;
					break;
				}
			} catch (NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		contentIterator = ccFolder1.getIterator();
		folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue1);
		
		if (contentIterator.hasNext()) {
			xtvEvent = (XTVEvent) contentIterator.next();
			TestLog.info("Event name: " + xtvEvent.getName());
			xtvEventLocator = (XTVEventLocator)xtvEvent.getEventLocator();
			try {
				StreamManager.getInstance().registerListener(
						StreamListener.STREAM_STATE_LISTENER, this);
				resourceConflictManager.registerConflictEventListenerEx(STREAM_TUNE_STATE_LISTENER, this);
				StreamManager.getInstance().playback(xtvEventLocator, positionOffset);
				stall(WAIT_TIME_FOR_1_MIN);
			} catch (InvalidParameterException e) {
				FolderListSuite.printErrorMessage(e);
			} catch (StreamException e) {
				FolderListSuite.printErrorMessage(e);
			}

		}
	}

	public void streamStateChanged(int streamType, int newState) {
		XTVEvent xtvEvent = null;
		TestLog.info("Callback for streamstateChanged");
		TestLog.info("StreamType : " + streamType + "and NewState : "
				+ newState);

		if (newState == StreamStateListener.STREAM_STARTED
				&& streamType == StreamType.PLAYBACK) {
			isStreamStateNotificationRecieved = true;
			TestLog.info("Stream state notification recieved");
			TestLog.info("Tune to channel"); 
			int waitForOperationCompleted = eventListHelper
					.performSuceesfulTune();
			stall(waitForOperationCompleted);
			
			if (contentIterator.hasNext() && (!secondStatus)) {
				xtvEvent = (XTVEvent) contentIterator.next();
				TestLog.info("Event name: " + xtvEvent.getName());
				xtvEventLocator = (XTVEventLocator)xtvEvent.getEventLocator();
				try {
					StreamManager.getInstance().playback(xtvEventLocator, positionOffset);
					stall(WAIT_TIME_FOR_1_MIN);
					secondStatus = true;
				} catch (InvalidParameterException e) {
					FolderListSuite.printErrorMessage(e);
				} catch (StreamException e) {
					FolderListSuite.printErrorMessage(e);
				}
			} else {
				try {
					StreamManager.getInstance().deRegisterListener(
							StreamListener.STREAM_STATE_LISTENER, this);
					/* Stop any stream that is running */
					try {
						StreamManager.getInstance().getStream().stop();
						stall(WAIT_TIME_FOR_1_MIN);
					} catch (StreamException e) {
						FolderListSuite.printErrorMessage(e);
					}
				} catch (InvalidParameterException e) {
					FolderListSuite.printErrorMessage(e);
				}
				folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
				TestLog.info("Folder Lock status " + folder1Prop.getProperty(ContentCollectionPropertyType.LOCK_ENABLED));
				status = true;
			}
		} else {
			TestLog.info("No STREAM_STARTED callBack : TestCase Failed");
			status = false;
		}
	}
	
	public void conflictNotificationEx(ConflictInfo conflictInfo) {
		TestLog.info("Callback for conflictNotificationEx");
		TestLog.info("conflictInfo :type " + conflictInfo.getConflictType() + "getNotificationType: "
				+ conflictInfo.getConflictType() + "getConflictReason: " + conflictInfo.getConflictReason());
		
	}
	
	public void unInit() {
		TestLog.info("FolderList_037_PlaybackMultipleContentsOfFolderThenLockIt unInit() start");

		folder1Prop = null;
		ccFolder1 = null;
		xtvEventLocator = null;

		if (status && secondStatus) {
			TestLog.info("FolderList_037_PlaybackMultipleContentsOfFolderThenLockIt PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_037_PlaybackMultipleContentsOfFolderThenLockIt FAIL");
			setResult(FAIL);
		}
	}


}
