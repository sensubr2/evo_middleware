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
 *  File Name           	:  FolderList_047_TryToSetFolderPorpertyTypeNameAndValueBeingBoolean.java
 *  Description				:  Set folder prop type name with value being boolean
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
 * 2. then try to set property name with boolean value    
 */
public class FolderList_047_TryToSetFolderPorpertyTypeNameAndValueBeingBoolean extends TestCase{

	boolean status;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    Boolean folderName;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_047_TryToSetFolderPorpertyTypeNameAndValueBeingBoolean Inside init");
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_047_TryToSetFolderPorpertyTypeNameAndValueBeingBoolean Inside execute");
		try {
			/*Passing boolean folderName argument */
			ccProperty.setProperty(ContentCollectionPropertyType.NAME, folderName);
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_047_TryToSetFolderPorpertyTypeNameAndValueBeingBoolean Inside uninit");
		if(status) {
			TestLog.info("FolderList_047_TryToSetFolderPorpertyTypeNameAndValueBeingBoolean PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_047_TryToSetFolderPorpertyTypeNameAndValueBeingBoolean FAIL");
			setResult(FAIL);
		}
		
	}

}
