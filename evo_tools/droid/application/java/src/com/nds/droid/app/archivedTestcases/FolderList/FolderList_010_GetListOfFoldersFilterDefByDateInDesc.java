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
 *  File Name           	:  FolderList_010_GetListOfFoldersFilterDefByDateInDesc.java
 *  Description				:  Get the list of folders created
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
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;
import com.nds.epg.content.management.ContentCollectionSortType;
/**
 * Get the list of folders created with default option
 * sorted by date in descending order
 */
public class FolderList_010_GetListOfFoldersFilterDefByDateInDesc extends TestCase {

	boolean status;
	boolean initStatus;
	boolean ApiStatus;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_010_GetListOfFoldersFilterDefByDateInDesc Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		TestLog.info("ContentCollectionFactory.getInstance");
		ccBrowser = ContentCollectionBrowser.getInstance();
		TestLog.info("ContentCollectionBrowser.getInstance");
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();
		TestLog.info("ContentCollectionFilter.getContentCollectionFilter");

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_010_GetListOfFoldersFilterDefByDateInDesc Inside execute");
			
		SortCriteria sortCriteria = new SortCriteria();
		
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_DEFAULT);
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_DESCENDING);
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
		TestLog.info("FolderList_010_GetListOfFoldersFilterDefByDateInDesc Inside uninit");
		//Clean up
		System.gc();
		
		if(status) {
			TestLog.info("FolderList_010_GetListOfFoldersFilterDefByDateInDesc PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_010_GetListOfFoldersFilterDefByDateInDesc FAIL");
			setResult(FAIL);
		}
	}
}
