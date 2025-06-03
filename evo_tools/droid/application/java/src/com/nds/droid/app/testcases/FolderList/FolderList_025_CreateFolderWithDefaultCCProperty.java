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
 *  Task/Module Name		:  Folder list
 *  File Name           	:  FolderList_025_CreateFolderWithDefaultCCProperty.java
 *  Description				:  To create a new folder with default content collection prop 
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;
import com.nds.epg.content.management.ContentCollection;

/**
 * Create new folder. 
 * Steps:
 * 1. Get an instance of ContentCollectionFactory
 * 2. Get an instance of ContentCollectionProperty
 * 3. createContentCollection is used to create the folder without
 *    setting properties.
 */
public class FolderList_025_CreateFolderWithDefaultCCProperty extends TestCase {

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_025_CreateFolderWithDefaultCCProperty Inside init");
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_025_CreateFolderWithDefaultCCProperty Inside execute");
		try {
			ccFolder = ccFactory.createContentCollection(
						ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER, ccProperty);
			
			if (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType()) {
				ccProperty = ccFolder.getCollectionProperty();
				TestLog.info("Created folder name is: " + ccProperty.getProperty(ContentCollectionPropertyType.NAME));
				status = true;
			}
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
		} catch (ContentCollectionException e){
			FolderListSuite.printErrorMessage(e);
		} 
		
	}

	public void unInit() {
		TestLog.info("FolderList_025_CreateFolderWithDefaultCCProperty Inside uninit");
		if(status) {
			TestLog.info("FolderList_025_CreateFolderWithDefaultCCProperty PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_025_CreateFolderWithDefaultCCProperty FAIL");
			setResult(FAIL);
		}
		
	}

}
