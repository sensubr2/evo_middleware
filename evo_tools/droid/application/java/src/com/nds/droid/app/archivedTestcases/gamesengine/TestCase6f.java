/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Games Engine
 *  File Name               :  TestCase6f.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.Image;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Create and destroy the image and create a image with the same image id
 * 
 * @author prathikr
 * 
 */
public class TestCase6f extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;
	private String currentFileName = "";
	private boolean testCasepassed;
	private Image currentImage;
	private int imageID = gamesengineSuite.getUniqueImageId();
	private int imageCount = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6f] [init] " + e.getMessage());
		}
		try {
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6f] [init] " + e.getMessage());
		}
		stall(gamesengineSuite.STALL_TIME + 3000); 
		//Stall at multiple location does not add any additional wait as the wait for whole block not line 
		return true;
	}

	public void execute() {

		if (testCasepassed) {
			TestLog.debug("[TestCase6f] [unInit] Test case passed");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase6f] [unInit] Test case failed");
			setResult(FAIL);
		}
	}

	public void unInit() {
		currentImage = null;
		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			TestLog.debug("IOException caught while closing the file" + e.getMessage());
		}
		System.gc();
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6f] [fileStateChanged] " + file.getName());
		if (!(currentFileName.equals(file.getName()))) {
			currentFileName = file.getName();
			try {
				currentImage = new Image(file, imageID);
				testCasepassed = true;
				TestLog.debug("[TestCase6f] [fileStateChanged] Sucessfully created image " + currentImage.getID());
				imageCount++;
			} catch (Exception e) {
				testCasepassed = false;
				TestLog.debug("[TestCase6f] [fileStateChanged] Exception caught"
						+ e.getMessage());
			}
			currentImage = null;
			
			System.gc(); // needed so that previous object can be destroyed and the id reassigned
		}
	}

}
