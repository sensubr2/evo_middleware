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
 *  File Name           	:  FolderList_064_TryToGetContentIteratorWithDefaultCollectionFilter.java
 *  Description				:  Get content iterator with default collection filter
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.SortCriteria;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentIterator;

public class FolderList_064_TryToGetContentIteratorWithDefaultCollectionFilter extends TestCase {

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
		TestLog.info("FolderList_064_TryToGetContentIteratorWithDefaultCollectionFilter Inside init");
		
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_064_TryToGetContentIteratorWithDefaultCollectionFilter Inside execute");

		/* Using the default content collection filter to get iterator */
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext() && (cIterator != null)) {
			ccFolder = (ContentCollection) cIterator.next();
			ccProperty = ccFolder.getCollectionProperty();
			TestLog.info("Folder Name" + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
			status = true;
		}
	}

	public void unInit() {
		TestLog.info("FolderList_064_TryToGetContentIteratorWithDefaultCollectionFilter Inside uninit");
		if(status) {
			TestLog.info("FolderList_064_TryToGetContentIteratorWithDefaultCollectionFilter PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_064_TryToGetContentIteratorWithDefaultCollectionFilter FAIL");
			setResult(FAIL);
		}
	}
}
