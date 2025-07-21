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
 *  Task/Module Name		:  FolderList Part1
 *  File Name           	:  FolderList_009_GetListOfFoldersFilterDefByDateInAsc.java
 *  Description				:  Get the list of folders created
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollectionSortType;

/**
 * Get the list of folders created 
 * Steps:
 * 1. Get an instance of content collection browser and filter
 * 2. Then set the content collection filter default optn with sortType Date and sortOrder Ascending
 * 3. Then get the content iterator from browser to navigate
 */
public class FolderList_009_GetListOfFoldersFilterDefByDateInAsc extends TestCase {

	boolean status;
	boolean initStatus;
	boolean ApiStatus;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_009_GetListOfFoldersFilterDefByDateInAsc Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		TestLog.info("ContentCollectionBrowser.getInstance");
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		TestLog.info("ContentCollectionFilter.getContentCollectionFilter");

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_009_GetListOfFoldersFilterDefByDateInAsc Inside execute");
			
		SortCriteria sortCriteria = new SortCriteria();
		
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_DEFAULT);
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		TestLog.info("set Criteria");
		cIterator = ccBrowser.getContentIterator(ccFilter);
		TestLog.info("Filter Type:" + ccFilter.getSortCriteria().getType() + "Filter Order:" + ccFilter.getSortCriteria().getOrder()  );
		TestLog.info("got Content Iterator");

		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			status = true;
		}
	
	}

	public void unInit() {
		TestLog.info("FolderList_009_GetListOfFoldersFilterDefByDateInAsc Inside uninit");
		//Clean up
		System.gc();
		
		if(status) {
			TestLog.info("FolderList_009_GetListOfFoldersFilterDefByDateInAsc PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_009_GetListOfFoldersFilterDefByDateInAsc FAIL");
			setResult(FAIL);
		}
		
	}


}
