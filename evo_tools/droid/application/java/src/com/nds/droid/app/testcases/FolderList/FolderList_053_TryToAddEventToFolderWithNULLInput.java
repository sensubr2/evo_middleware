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
 *  File Name           	:  FolderList_053_TryToAddEventToFolderWithNULLInput.java
 *  Description				:  Adding null content to the folder
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.core.content.Content;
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

/**
 * [Steps]-
 * 1. Get an instance of the content collection browser
 * 2. Get an instance of the content collection filter
 * 3. Get a non empty folder from the list
 * 4. then try to add null content to folder    
 */
public class FolderList_053_TryToAddEventToFolderWithNULLInput extends TestCase{

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_053_TryToAddEventToFolderWithNULLInput Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_053_TryToAddEventToFolderWithNULLInput Inside execute");

		Content content = null;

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
			TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(!ccFolder.isEmpty()) {
				break;
			}
		}

		try {
			/* Trying to add null content */
			ccFolder.add(content);
		} catch (IllegalArgumentException e1) {
			FolderListSuite.printErrorMessage(e1);
			status = true;
		} catch (UnsupportedOperationException e1) {
			FolderListSuite.printErrorMessage(e1);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_053_TryToAddEventToFolderWithNULLInput Inside uninit");
		if(status) {
			TestLog.info("FolderList_053_TryToAddEventToFolderWithNULLInput PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_053_TryToAddEventToFolderWithNULLInput FAIL");
			setResult(FAIL);
		}	
	}
}
