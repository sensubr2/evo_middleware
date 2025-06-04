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
 *  File Name           	:  FolderList_032_LockTheFolderThenUpdateFolderProperties.java
 *  Description				:  Lock the folder then update folder properties
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;

/** 
 * [Steps]-
 * 1. Get the folder
 * 2. Enable its lock status
 * 3. then update the folder property
 */

public class FolderList_032_LockTheFolderThenUpdateFolderProperties extends TestCase {

	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	SortCriteria sortCriteria;
	ContentIterator cIterator;
	ContentCollection ccFolder;
	ContentCollection ccFolder1;
	ContentCollectionProperty folder1Prop;
	boolean status;
	Boolean bvalue = new Boolean(true);
	Integer intValue = new Integer(EPGTime.getUTCCurrentTime());

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_032_LockTheFolderThenUpdateFolderProperties init() start");
		
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_032_LockTheFolderThenUpdateFolderProperties execute() start");
		
		/* Get the list of available folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_DEFAULT);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_NONE);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccFolder1 = ccFolder;
			break;
		}

		folder1Prop = ccFolder1.getCollectionProperty();
		
		/* Check lock status and change it */
		try {
			TestLog.info("Lock status of folder: Before: " + folder1Prop.getProperty(ContentCollectionPropertyType.LOCK_ENABLED));
			folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
			TestLog.info("Lock status of folder: After: " + folder1Prop.getProperty(ContentCollectionPropertyType.LOCK_ENABLED));
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
			status = false;
		}
		
		/* Check name of folder and change it */
		try {
			TestLog.info("Name of folder: Before: " + folder1Prop.getProperty(ContentCollectionPropertyType.NAME));
			folder1Prop.setProperty(ContentCollectionPropertyType.NAME, "NewTC24Name");
			TestLog.info("Name of folder: After: " + folder1Prop.getProperty(ContentCollectionPropertyType.NAME));
			status = true;
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
			status = false;
		}

	}

	public void unInit() {
		TestLog.info("FolderList_032_LockTheFolderThenUpdateFolderProperties unInit() start");
		
		folder1Prop = null;
		ccFolder1 = null;

		if (status) {
			TestLog.info("FolderList_032_LockTheFolderThenUpdateFolderProperties PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_032_LockTheFolderThenUpdateFolderProperties FAIL");
			setResult(FAIL);
		}
	}


}
