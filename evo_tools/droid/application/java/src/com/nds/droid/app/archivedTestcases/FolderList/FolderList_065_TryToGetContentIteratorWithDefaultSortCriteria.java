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
 *  File Name           	:  FolderList_065_TryToGetContentIteratorWithDefaultSortCriteria.java
 *  Description				:  Get content iterator with default sort criteria
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentIterator;

public class FolderList_065_TryToGetContentIteratorWithDefaultSortCriteria extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_065_TryToGetContentIteratorWithDefaultSortCriteria Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_065_TryToGetContentIteratorWithDefaultSortCriteria Inside execute");

		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		if(cIterator.hasNext() && (cIterator != null)) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			status = true;
		} else {
			TestLog.info("content Iterator cannot be null");
		}
	
	}

	public void unInit() {
		TestLog.info("FolderList_065_TryToGetContentIteratorWithDefaultSortCriteria Inside uninit");
		if(status) {
			TestLog.info("FolderList_065_TryToGetContentIteratorWithDefaultSortCriteria PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_065_TryToGetContentIteratorWithDefaultSortCriteria FAIL");
			setResult(FAIL);
		}
	}
}
