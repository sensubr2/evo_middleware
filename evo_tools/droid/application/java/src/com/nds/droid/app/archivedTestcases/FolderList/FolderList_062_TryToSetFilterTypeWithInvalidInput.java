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
 *  File Name           	:  FolderList_062_TryToSetFilterTypeWithInvalidInput.java
 *  Description				:  Set filter type with invalid input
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
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;

public class FolderList_062_TryToSetFilterTypeWithInvalidInput extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    ContentCollectionBrowser ccBrowser;
    ContentCollectionFilter ccFilter;
    ContentIterator cIterator;
    SortCriteria sortCriteria;
    int invalidFilterType = -4;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_062_TryToSetFilterTypeWithInvalidInput Inside init");
		
		tcp = param;
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_062_TryToSetFilterTypeWithInvalidInput Inside execute");

		try {
			/* Get the list of ContentCollections */
			ccFilter.setFilter(invalidFilterType);
			sortCriteria = ccFilter.getSortCriteria();
			sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
			sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
			ccFilter.setSortCriteria(sortCriteria);
		}  catch (Exception e) {
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
	
	}

	public void unInit() {
		TestLog.info("FolderList_062_TryToSetFilterTypeWithInvalidInput Inside execute");
		if(status) {
			TestLog.info("FolderList_062_TryToSetFilterTypeWithInvalidInput PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_062_TryToSetFilterTypeWithInvalidInput FAIL");
			setResult(FAIL);
		}
		
	}


}
