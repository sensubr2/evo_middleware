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
 *  Task/Module Name		:  Embratel FolderList Part1
 *  File Name           	:  FolderList_022_LockTheFolderThenRemoveAllContents.java
 *  Description				:  Update folder property
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.xtvsi.XTVEvent;
import com.nds.epg.content.management.SortCriteria;

/**
 * Enable the folder lock status then remove all events 
 * Steps:
 * 1. get the content iterator from browser to navigate and to get one Folder
 * 2. then get an instance of Content collection property and 
 * 3. use setPorperty method to change the lock status
 * 4. try to remove all contents of folder
 */
public class FolderList_022_LockTheFolderThenRemoveAllContents extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    XTVEvent event;
    SortCriteria sortCriteria;
    Boolean bvalue = new Boolean(true);
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_022_LockTheFolderThenRemoveAllContents Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_022_LockTheFolderThenRemoveAllContents Inside execute");

		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("folder name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(!ccFolder.isEmpty())
				break;
		}
		try {
			ccProperty.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);
			ccFolder.updateCollectionProperty(ccProperty);
			TestLog.info("Folder Lock status: " + ccProperty.getProperty(ContentCollectionPropertyType.LOCK_ENABLED));
			if(ccProperty.getProperty(ContentCollectionPropertyType.LOCK_ENABLED) == bvalue) {
				TestLog.info("Lock is enabled, now delete the items");
				if (!ccFolder.isEmpty()) {
					TestLog.info("Folder size: " + ccFolder.getChildCount());
					try {
						status = ccFolder.removeAll();
					} catch (UnsupportedOperationException e) {
						FolderListSuite.printErrorMessage(e);
					}
				} else {
					TestLog.info("No folder is non empty");
					status = false;
				}
			}
		} catch (IllegalArgumentException e) {
			FolderListSuite.printErrorMessage(e);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_022_LockTheFolderThenRemoveAllContents Inside uninit");
		
		if(!status) {
			TestLog.info("FolderList_022_LockTheFolderThenRemoveAllContents PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_022_LockTheFolderThenRemoveAllContents FAIL");
			setResult(FAIL);
		}
	}
}
