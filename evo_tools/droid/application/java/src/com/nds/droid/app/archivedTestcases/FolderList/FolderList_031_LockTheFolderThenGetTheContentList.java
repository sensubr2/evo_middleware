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
 *  File Name           	:  FolderList_031_LockTheFolderThenGetTheContentList.java
 *  Description				:  Lock the folder then get the content list
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.xtvsi.XTVEvent;

/** 
 * [Steps]-
 * 1. Get the folder and lock it
 * 2. then try to get content list of folder
 */

public class FolderList_031_LockTheFolderThenGetTheContentList extends TestCase {

	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	SortCriteria sortCriteria;
	ContentIterator cIterator;
	ContentCollection ccFolder;
	ContentCollection ccFolder1;
	ContentCollectionProperty folder1Prop;
	XTVEvent xtvEvent = null;
	boolean status;
	ContentIterator contentIterator = null;
	Boolean bvalue = new Boolean(true);

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_031_LockTheFolderThenGetTheContentList init() start");
		
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_031_LockTheFolderThenGetTheContentList execute() start");
		
		/* Get the list of available folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_DEFAULT);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_NONE);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			if(!ccFolder.isEmpty()) {
				ccFolder1 = ccFolder;
				break;
			}
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
		
		TestLog.info("Name of folder " + folder1Prop.getProperty(ContentCollectionPropertyType.NAME));
		contentIterator = ccFolder1.getIterator();

		TestLog.info("folder child cnt:" + ccFolder1.getChildCount());
		/* Get the content list */
		while (contentIterator.hasNext()) {
			try {
				xtvEvent = (XTVEvent) contentIterator.next();
			} catch (NoSuchElementException e) {
				FolderListSuite.printErrorMessage(e);
			}
			TestLog.info("Event Channel name : " + xtvEvent.getEventChannelName());
			status = true;
		}
	}

	public void unInit() {
		TestLog.info("FolderList_031_LockTheFolderThenGetTheContentList unInit() start");

		folder1Prop = null;
		ccFolder1 = null;
		xtvEvent = null;
		contentIterator = null;

		if (status) {
			TestLog.info("FolderList_031_LockTheFolderThenGetTheContentList PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_031_LockTheFolderThenGetTheContentList FAIL");
			setResult(FAIL);
		}
	}
}
