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
 *  File Name           	:  FolderList_040_AddingSameXTVEventToTwoDiffFolders.java
 *  Description				:  Adding same xtv event to two folders
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.app.helper.RecordHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.xtvsi.XTVEventList;
import com.nds.epg.xtvsi.XTVFilterType;

/**
 * [Steps]-
 * 1. Get an iterator of content collection list
 * 2. Get two different folders, try to add same xtvEvent to both 
 * 3. Both addition should succeed    
 */
public class FolderList_040_AddingSameXTVEventToTwoDiffFolders extends TestCase{

	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	SortCriteria sortCriteria;
	ContentIterator cIterator;
	ContentCollection ccFolder;
	ContentCollection ccFolder1;
	ContentCollection ccFolder2;
	boolean folderStatus;
	boolean status1;
	boolean status2;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_040_AddingSameXTVEventToTwoDiffFolders init() start");
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_040_AddingSameXTVEventToTwoDiffFolders execute() start");
		
		XTVEvent xtvEvent = null;
		XTVEventList xtvEventList = null;
		RecordHelper recordHelper = new RecordHelper();
		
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
			ccFolder1 = (ContentCollection) cIterator.next();
			ccFolder2 = (ContentCollection) cIterator.next();
			break;
		}

		/* get the xtv event list */
		try {
			xtvEventList = recordHelper.getXTVEventListForType(XTVFilterType.RECORD);
			TestLog.info("Got event list");
		} catch (InvalidParameterException e1) {
			FolderListSuite.printErrorMessage(e1);
		} catch (BookingException e1) {
			FolderListSuite.printErrorMessage(e1);
		}

		if (null == xtvEventList){
			TestLog.info("[CreateFolderAddAnEvent][execute()] Getting xtv Event List returned NULL ");
		} else {
			TestLog.info("[CreateFolderAddAnEvent][execute()] Got xtv Event List size " + xtvEventList.size());
		}				

		try {
			/* Get an event to add to folders */
			xtvEvent = (XTVEvent) xtvEventList.elementAt(1);
		} catch (NoSuchElementException e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		try {
			status1 = ccFolder1.add(xtvEvent);
			
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		try {
			status2 = ccFolder2.add(xtvEvent);
			
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
	}

	
	public void unInit() {
		TestLog.info("FolderList_040_AddingSameXTVEventToTwoDiffFolders unInit() start");
		
		ccFilter = null;
		sortCriteria = null;
		ccBrowser = null;
		cIterator = null;
		ccFolder1 = null;
		ccFolder2 = null;

		if (status1 && status2) {
			TestLog.info("FolderList_040_AddingSameXTVEventToTwoDiffFolders PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_040_AddingSameXTVEventToTwoDiffFolders FAIL");
			setResult(FAIL);
		}
	}


}
