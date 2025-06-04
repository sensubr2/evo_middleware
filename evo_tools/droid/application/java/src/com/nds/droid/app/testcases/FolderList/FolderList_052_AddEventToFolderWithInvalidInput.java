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
 *  File Name           	:  FolderList_052_AddEventToFolderWithInvalidInput.java
 *  Description				:  Set creation time folder property with value boolean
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

/**
 * [Steps]-
 * 1. Get an instance of the content collection browser
 * 2. Get an instance of the content collection filter
 * 3. Get a non empty folder from the list
 * 4. then try to add invalid content to folder    
 */

public class FolderList_052_AddEventToFolderWithInvalidInput extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_052_AddEventToFolderWithInvalidInput Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_052_AddEventToFolderWithInvalidInput Inside execute");
		
		/* Get the list of ContentCollections */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(!ccFolder.isEmpty()) {
				break;
			}
		}
		
		try {
			/* Try to add invalid content */
			ccFolder.add(ccFolder);
		} catch (IllegalArgumentException e1) {
			FolderListSuite.printErrorMessage(e1);
			
		} catch (UnsupportedOperationException e1) {
			FolderListSuite.printErrorMessage(e1);
			status = true;
		}
	}

	public void unInit() {
		TestLog.info("FolderList_052_AddEventToFolderWithInvalidInput Inside uninit");
		if(status) {
			TestLog.info("FolderList_052_AddEventToFolderWithInvalidInput PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_052_AddEventToFolderWithInvalidInput FAIL");
			setResult(FAIL);
		}	
	}
}
