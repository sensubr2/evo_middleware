/****************************************************************************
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
 *  File Name               :  TestCase6s.java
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
 * 
 * Creation of image sprite using constructor imageSprite(imageArray) should not
 * thrown any exception
 * 
 */
public class TestCase6s extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;

	private Image[] imgArray = new Image[2];

	private int imageCount = 0;

	private boolean testCasePassed;

	public boolean init(String sequenceId, TestCaseParam param) {

		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);

		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[ImageSpritesTC] [execute] Exception caught "
					+ "while openinf a file");
		}
		
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		ImageSprite imgs;
		if (imageCount == 2) {
			try {
				imgs = new ImageSprite(imgArray);
				testCasePassed = true;
			} catch (GamesEngineException e) {
				testCasePassed = false;
				TestLog.debug("[TestCase6s] [fileStateChanged] Exception caught while creating image sprite using"
								+ " constructor: test case failed");
			}
		}

		if (testCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}

	}

	public void unInit() {
		coreFile1 = null;
		coreFile2 = null;
		imgArray = null;
		System.gc();
	}

	public void fileStateChanged(CoreFile arg0, int arg1) {

		if ((arg1 & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			TestLog.debug("imageCount::::" + imageCount + arg0);
			try {
				imgArray[imageCount] = new Image(arg0, gamesengineSuite.getUniqueImageId());
				imageCount++;
			} catch (Exception e) {
				TestLog.debug("" + e);
			}

		}
	}
}
