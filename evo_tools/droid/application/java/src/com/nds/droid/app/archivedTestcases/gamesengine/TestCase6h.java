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
 *  File Name               :  TestCase6h.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Traverse through the frames and validate the results using the
 * getCurrentFrame() API.
 * 
 */
public class TestCase6h extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;
	private Image[] imgArray = new Image[2];
	private int imageCount = 0;
	private String currentFileName = "";
	private boolean testCasepassed = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6h] [execute] " + e.getMessage());
		}

		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (imageCount == 2) {
			ImageSprite imgs = new ImageSprite(imgArray);
			int currentFrame = imgs.getFrame();
			imgs.nextFrame();
			int afterChangeFrame = imgs.getFrame();

			if (afterChangeFrame != currentFrame + 1) {
				TestLog
						.debug("[TestCase6h] [fileStateChanged] Expected frame position is "
								+ currentFrame + 1);
				testCasepassed = false;
			} else {
				testCasepassed = true;
			}
		} else {
			TestLog.debug("[TestCase6h] [execute] Loading incomplete");
			testCasepassed = false;
		}

		if (testCasepassed) {
			TestLog.debug("[TestCase6h] [execute] Test case passed");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase6h] [execute] Test case failed");
			setResult(FAIL);
		}
	}

	public void unInit() {
		
		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			TestLog.debug("IOException caught while closing the file" + e.getMessage());
		}
		System.gc();
		imgArray = null;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6h] [fileStateChanged] " + file.getName());
		if (!(currentFileName.equals(file.getName()))) {
			currentFileName = file.getName();
			imgArray[imageCount] = new Image(file, gamesengineSuite
					.getUniqueImageId());
			imageCount++;
			TestLog
					.debug("[TestCase6h] [fileStateChanged] The length of the array"
							+ imgArray.length);
		}
	}
}
