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
 *  File Name           	:  FolderList_058_UpdateFolderPropertyWithNullArgument.java
 *  Description				:  Try to update folder property with null input argument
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
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;

public class FolderList_058_UpdateFolderPropertyWithNullArgument extends TestCase{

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
		TestLog.info("FolderList_058_UpdateFolderPropertyWithNullArgument Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_058_UpdateFolderPropertyWithNullArgument Inside execute");

		try {
			/* Get the list of ContentCollections */
			ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
			sortCriteria = ccFilter.getSortCriteria();
			sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			ccFilter.setSortCriteria(sortCriteria);
		} catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
		}
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			if(!ccFolder.isEmpty()) {
				break;
			}
		}
		ccProperty = null;
		
		try {
			status = ccFolder.updateCollectionProperty(ccProperty);
			TestLog.info("Updated collection prop status: " + status);
		} catch (IllegalArgumentException e1) {
			FolderListSuite.printErrorMessage(e1);
			status = true;
		} catch (UnsupportedOperationException e1) {
			FolderListSuite.printErrorMessage(e1);
		}
	}

	public void unInit() {
		TestLog.info("FolderList_058_UpdateFolderPropertyWithNullArgument Inside uninit");
		if(status) {
			TestLog.info("FolderList_058_UpdateFolderPropertyWithNullArgument PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_058_UpdateFolderPropertyWithNullArgument FAIL");
			setResult(FAIL);
		}	
	}
}
