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
 *  File Name           	:  FolderList_044_TryToCreateFolderWithNULLContentCollectionProperty.java
 *  Description				:  Create folder with null content collection property
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollectionException;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionFactory;
import com.nds.epg.content.management.ContentCollectionProperty;

/**
 * [Steps]-
 * 1. Get an instance of content collection factory
 * 2. then try to create content collection with NULL content collection property    
 */
public class FolderList_044_TryToCreateFolderWithNULLContentCollectionProperty extends TestCase{

	boolean status;
	TestCaseParam tcp;
    ContentCollectionFactory ccFactory;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_044_TryToCreateFolderWithNULLContentCollectionProperty Inside init");
		tcp = param;
		ccFactory = ContentCollectionFactory.getInstance();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_044_TryToCreateFolderWithNULLContentCollectionProperty Inside execute");
		try {
			/* Try to create folder with NULL content collection property */	
			ccFolder = ccFactory.createContentCollection(
					ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER, ccProperty);
			
			if ((ccFolder != null) && (ContentCollectionFactory.CONTENT_COLLECTION_TYPE_FOLDER == ccFolder.getType())) {
				TestLog.info("Tc36 folder is been created");
			}
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		} catch (ContentCollectionException e){
			FolderListSuite.printErrorMessage(e);
		} 
		
	}

	public void unInit() {
		TestLog.info("FolderList_044_TryToCreateFolderWithNULLContentCollectionProperty Inside uninit");
		if(status) {
			TestLog.info("FolderList_044_TryToCreateFolderWithNULLContentCollectionProperty PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_044_TryToCreateFolderWithNULLContentCollectionProperty FAIL");
			setResult(FAIL);
		}
		
	}
}
