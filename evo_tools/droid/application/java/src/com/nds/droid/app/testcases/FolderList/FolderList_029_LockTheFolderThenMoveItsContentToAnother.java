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
 *  File Name           	:  FolderList_029_LockTheFolderThenMoveItsContentToAnother.java
 *  Description				:  Lock the folder then move its content to another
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
import com.nds.epg.xtvsi.XTVEvent;

/** 
 * [Steps]-
 * 1. Get two non empty folders
 * 2. Lock one of the folder
 * 3. then move content of locked folder to another  
 */

public class FolderList_029_LockTheFolderThenMoveItsContentToAnother extends TestCase {

	private ContentCollectionBrowser ccBrowser;
	private ContentCollectionFilter ccFilter;
	private SortCriteria sortCriteria;
	private ContentIterator cIterator;
	private ContentCollection ccFolder;
	private ContentCollection ccFolder1;
	private ContentCollection ccFolder2;
	private ContentCollectionProperty folder1Prop;
	private XTVEvent xtvEvent;
	private boolean status;
	private boolean remvStatus;
	private boolean addStatus;
	private boolean folderStatus;
	private ContentIterator contentIterator;
	Boolean bvalue = new Boolean(false);

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_029_LockTheFolderThenMoveItsContentToAnother init() start");
		
		ccBrowser = ContentCollectionBrowser.getInstance();
		ccFilter = ContentCollectionFilter.getContentCollectionFilter();

		return true;
	}

	public void execute() {
		TestLog.info("FolderList_029_LockTheFolderThenMoveItsContentToAnother execute() start");
		
		/* Get the list of available folders */
		ccFilter.setFilter(ContentCollectionFilterType.FILTER_NONE);
		sortCriteria = ccFilter.getSortCriteria();
		sortCriteria.setType(ContentCollectionSortType.SORT_TYPE_CREATION_DATE);
		sortCriteria.setOrder(SortCriteria.SORT_ORDER_ASCENDING);
		ccFilter.setSortCriteria(sortCriteria);
		
		cIterator = ccBrowser.getContentIterator(ccFilter);
		
		while(cIterator.hasNext()) {
			ccFolder = (ContentCollection) cIterator.next();
			if(!ccFolder.isEmpty()) {
				if(!folderStatus) {
					ccFolder1 = ccFolder;
					folderStatus = true;
				} else {
					ccFolder2 = ccFolder;
					status = true;
					break;
				}
			}
		}
		do {
			if(ccFolder1 != null && ccFolder2 != null) {
				folder1Prop = ccFolder1.getCollectionProperty();
				folder1Prop.setProperty(ContentCollectionPropertyType.LOCK_ENABLED, bvalue);

				TestLog.info("checking content in folder1 : " + ccFolder1.isEmpty());

				TestLog.info("checking content in folder2 : " + ccFolder2.isEmpty());

				contentIterator = ccFolder1.getIterator();

				if (contentIterator.hasNext()) {
					xtvEvent = (XTVEvent) contentIterator.next();
					try {
						remvStatus = ccFolder1.remove(xtvEvent);
						TestLog.info("remvStatus : " + remvStatus);
					} catch (UnsupportedOperationException e) {
						FolderListSuite.printErrorMessage(e);
					} catch (NoSuchElementException e) {
						FolderListSuite.printErrorMessage(e);
					}

					if(remvStatus) {
						try {
							TestLog.info("Adding an event to folder");
							addStatus = ccFolder2.add(xtvEvent);
						} catch (IllegalArgumentException e) {
							FolderListSuite.printErrorMessage(e);
						}
					} else {
						TestLog.info("Delete status is false, which is not expected");
					}
				}
				if ((ccFolder1.contains(xtvEvent) == false) && 
						(ccFolder2.contains(xtvEvent) == true) && remvStatus && addStatus) {
					status = true;
				} else {
					status = false;
				}
			} else {
				TestLog.info("Folders are null");
				break;
			}
		}while(false);
	}

	public void unInit() {
		TestLog.info("FolderList_029_LockTheFolderThenMoveItsContentToAnother unInit() start");
		
		folder1Prop = null;
		ccFolder1 = null;
		ccFolder2 = null;
		xtvEvent = null;
		contentIterator = null;

		if (status) {
			TestLog.info("FolderList_029_LockTheFolderThenMoveItsContentToAnother PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_029_LockTheFolderThenMoveItsContentToAnother FAIL");
			setResult(FAIL);
		}
	}


}
