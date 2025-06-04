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
 *  File Name           	:  FolderList_050_SetFolderPorpertyTypeCreationTimeAndValueBeingBoolean.java
 *  Description				:  Set creation time folder property with value boolean
 *  Author              	:  Gururajk
 *
 *****************************************************************************/
package com.nds.droid.app.testcases.FolderList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.content.management.ContentCollection;
import com.nds.epg.content.management.ContentCollectionProperty;
import com.nds.epg.content.management.ContentCollectionPropertyType;

/**
 * [Steps]-
 * 1. Get an instance of content collection property
 * 2. then try to set property type creation time with value being boolean    
 */
public class FolderList_050_SetFolderPorpertyTypeCreationTimeAndValueBeingBoolean extends TestCase{

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    Boolean folderName;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_050_SetFolderPorpertyTypeCreationTimeAndValueBeingBoolean Inside init");
		tcp = param;
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_050_SetFolderPorpertyTypeCreationTimeAndValueBeingBoolean Inside execute");
		try {
			/*Passing Boolean folderName as argument */
			ccProperty.setProperty(ContentCollectionPropertyType.CREATION_TIME, folderName);
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_050_SetFolderPorpertyTypeCreationTimeAndValueBeingBoolean Inside uninit");
		if(status) {
			TestLog.info("FolderList_050_SetFolderPorpertyTypeCreationTimeAndValueBeingBoolean PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_050_SetFolderPorpertyTypeCreationTimeAndValueBeingBoolean FAIL");
			setResult(FAIL);
		}
		
	}

}
