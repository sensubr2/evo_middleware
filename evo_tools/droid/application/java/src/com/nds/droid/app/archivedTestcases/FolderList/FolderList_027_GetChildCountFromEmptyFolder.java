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
 *  File Name           	:  FolderList_027_GetChildCountFromEmptyFolder.java
 *  Description				:  Get the list of events from a empty folder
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
 * Get the list of events in a folder 
 * Steps:
 * 1. Get the content collection list iterator
 * 2. Then get one empty Folder
 * 3. then getChildCount from the empty folder
 */
public class FolderList_027_GetChildCountFromEmptyFolder extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    XTVEvent event;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_027_GetChildCountFromEmptyFolder Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_027_GetChildCountFromEmptyFolder Inside execute");
		int childCnt = 0;

		/* Reset the filter to get again list of folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_NAME);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name :" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(ccFolder.isEmpty())
				break;
		}
		
		childCnt = ccFolder.getChildCount();
		if(childCnt == 0) {
			TestLog.info("childCnt :" + ccFolder.getChildCount());
			status = true;
		}
	
	}

	public void unInit() {
		TestLog.info("FolderList_027_GetChildCountFromEmptyFolder Inside uninit");
		
		if(status) {
			TestLog.info("FolderList_027_GetChildCountFromEmptyFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_027_GetChildCountFromEmptyFolder FAIL");
			setResult(FAIL);
		}
		
	}


}
