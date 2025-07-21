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
 *  File Name               :  TestCase6n.java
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
 * The next frame() API of image sprite should not thrown any exceptions
 */
public class TestCase6n extends TestCase implements FileListener {

	private CoreFile coreFile1, corefile2;
	private Image[] imgArray = new Image[2];
	private int imageCount = 0;
	private boolean testCasePassed;

	public boolean init(String sequenceId, TestCaseParam param) {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		corefile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);

		try {
			coreFile1.open();
			corefile2.open();
		} catch (IOException e) {
			TestLog.debug("[ImageSpritenextFrameTC] [execute] Exception caught while creating image"
							+ e.getMessage());
		}

		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (imageCount == 2) {
			ImageSprite imgs = new ImageSprite(imgArray);
			try {
				imgs.nextFrame();
				testCasePassed = true;
			} catch (GamesEngineException e) {
				testCasePassed = false;
			}
		}

		if (testCasePassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
		imgArray = null;
		coreFile1 = null;
		corefile2 = null;
		System.gc();
	}

	public void fileStateChanged(CoreFile arg0, int arg1) {
		if ((arg1 & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			TestLog.debug("imageCount::::" + imageCount + arg0);
			try {
				imgArray[imageCount] = new Image(arg0, gamesengineSuite.getUniqueImageId());
				imageCount++;
			} catch (GamesEngineException e) {
				TestLog.debug("[ImageSpritenextFrameTC] [fileStateChanged] Exception"
								+ " caught while creating image");
			}	
		}
	}

}
