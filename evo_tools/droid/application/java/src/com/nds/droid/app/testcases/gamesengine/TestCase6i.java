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
 *  File Name               :  TestCase6i.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Use of setImages(Image []) to assign image array to the existing sprite
 * should not thrown any exception
 * 
 */
public class TestCase6i extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2, coreFile3;
	private static Image[] imgArray = new Image[3];
	private static ImageSprite imgs;
	private int imageCount = 0;
	private boolean testCasepassed = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile3 = new CoreFile("image3.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);

		try {
			coreFile1.open();
			coreFile2.open();
			coreFile3.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6i] [execute] " + e.getMessage());
		}
		
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		try {
			imgs.setImages(imgArray);
			testCasepassed = true;
		} catch (GamesEngineException e) {
			testCasepassed = false;
		}

		if (testCasepassed) {
			TestLog.debug("[TestCase6i] [unInit] Test case passed");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase6i] [unInit] Test case failed");
			setResult(FAIL);
		}
	}

	public void unInit() {
		
		try {
			coreFile1.close();
			coreFile2.close();
			coreFile3.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
		imgArray = null;
		imgs = null;
		System.gc();
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6i] [fileStateChanged] " + file.getName());

		if (imageCount == 0) {
			Image firstImage = new Image(file, gamesengineSuite.getUniqueImageId());
			imgArray[imageCount] = firstImage;
			imgs = new ImageSprite(firstImage);
			imageCount++;
		} else {
			imgArray[imageCount] = new Image(file, gamesengineSuite
					.getUniqueImageId());
			imageCount++;
			TestLog.debug("[TestCase6i] [fileStateChanged] The length of the array"
							+ imgArray.length);
		}

	}
}
