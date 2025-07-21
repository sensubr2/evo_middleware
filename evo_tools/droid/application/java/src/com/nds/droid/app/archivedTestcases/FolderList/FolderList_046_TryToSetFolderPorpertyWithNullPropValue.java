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
 *  File Name           	:  FolderList_046_TryToSetFolderPorpertyWithNullPropValue.java
 *  Description				:  Set folder property with null property value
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
 * 2. then try to set property with NULL property value    
 */
public class FolderList_046_TryToSetFolderPorpertyWithNullPropValue extends TestCase{

	boolean status;
	TestCaseParam tcp;
    ContentCollectionProperty ccProperty;
    ContentCollection ccFolder;
    String folderName;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("FolderList_046_TryToSetFolderPorpertyWithNullPropValue Inside init");
		tcp = param;
		ccProperty = ContentCollectionProperty.getContentCollectionProperty();
	
		return true;
	}
	
	public void execute() {
		TestLog.info("FolderList_046_TryToSetFolderPorpertyWithNullPropValue Inside execute");
		try {
			/*Passing Null folderName argument */
			ccProperty.setProperty(ContentCollectionPropertyType.NAME, folderName);
			
		} catch (IllegalArgumentException e){
			FolderListSuite.printErrorMessage(e);
			status = true;
		}
		
	}

	public void unInit() {
		TestLog.info("FolderList_046_TryToSetFolderPorpertyWithNullPropValue Inside uninit");
		if(status) {
			TestLog.info("FolderList_046_TryToSetFolderPorpertyWithNullPropValue PASS");
			setResult(PASS);
		} else {
			TestLog.info("FolderList_046_TryToSetFolderPorpertyWithNullPropValue FAIL");
			setResult(FAIL);
		}
		
	}

}
