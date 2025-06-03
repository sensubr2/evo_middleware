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
 *  File Name           	:  FolderList_019_LockFolderAndUnLockFolder.java
 *  Description				:  Lock the folder and then unlock the folder
 *  Author              	:  Gururajk
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionBrowser;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionFilter;
import com.nds.epg.content.management.ContentCollectionFilterType;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollectionSortType;
import com.nds.epg.content.management.ContentIterator;
import com.nds.epg.content.management.SortCriteria;

/* TestCase Description - 
 * [Steps]-
 * 1. Get a folder form the list
 * 2. Lock the folder if true then unlock it 
 */
public class FolderList_019_LockFolderAndUnLockFolder extends TestCase {

	ContentCollectionProperty ccProperty;
	ContentCollectionBrowser ccBrowser;
	ContentCollectionFilter ccFilter;
	ContentCollectionProperty contentCollectionPropertyLocking;
	ContentCollectionProperty contentCollectionPropertyUnLocking;
	ContentCollection contentCollection;
	SortCriteria sortCriteria;
	ContentCollection ccFolder;
	boolean status;
	boolean result;
	ContentIterator cIterator;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_019_LockFolderAndUnLockFolder init() start");

		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_019_LockFolderAndUnLockFolder execute() start");
		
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
			break;
		}
		TestLog.info("checking content in folder : " + ccFolder.isEmpty());

		contentCollectionPropertyLocking = ContentCollectionProperty.getContentCollectionProperty();

		Boolean value = new Boolean(true);

		contentCollectionPropertyLocking.setProperty(
				ContentCollectionPropertyType.LOCK_ENABLED, value);
		
		TestLog.info("Now update collection prop");
		result = ccFolder.updateCollectionProperty(contentCollectionPropertyLocking);

		if (result) {
			contentCollectionPropertyUnLocking = ContentCollectionProperty
					.getContentCollectionProperty();

			Boolean value1 = new Boolean(false);

			contentCollectionPropertyUnLocking.setProperty(
					ContentCollectionPropertyType.LOCK_ENABLED, value1);

			status = ccFolder.updateCollectionProperty(contentCollectionPropertyUnLocking);

		} else {
			status = false;
		}
	}

	public void unInit() {
		TestLog.info("FolderList_019_LockFolderAndUnLockFolder unInit() start");

		contentCollectionPropertyLocking = null;
		contentCollectionPropertyUnLocking = null;
		contentCollection = null;
		ccFolder = null;

		if (status) {
			TestLog.info("FolderList_019_LockFolderAndUnLockFolder PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_019_LockFolderAndUnLockFolder FAIL");
			setResult(FAIL);
		}
	}

}
