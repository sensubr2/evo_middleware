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
 *  File Name               :  TestCase6a.java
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
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Validate the current position of the frame using getFrame and setFrame.
 * 
 */
public class TestCase6a extends TestCase implements FileListener {

	private TestCaseParam tc = null;
	private CoreFile coreFile1, coreFile2;
	private Image[] imgArray = new Image[2];
	private int imageCount = 0;
	private int setFrame = 0, expectedResult = 0;
	private String currentFileName = "";
	private boolean testcasepassed = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		setFrame = ParameterExtractor.getIntParamValue(tc, "setFrame");
		expectedResult = ParameterExtractor.getIntParamValue(tc,
				"expectedResult");

		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);

		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6a] [init] " + e.getMessage());
		}

		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		if (imageCount == 2) {
			try {
				ImageSprite imgs = new ImageSprite(imgArray);
				imgs.setFrame(setFrame);
				TestLog
						.debug("[TestCase6a] [execute] current frame value"
								+ imgs.getFrame());

				if (expectedResult != imgs.getFrame()) {
					TestLog
							.debug("[TestCase6a] [execute] Expected value of the frame "
									+ expectedResult
									+ "current value"
									+ imgs.getFrame());
					testcasepassed = false;
				} else {
					testcasepassed = true;
				}
			} catch (GamesEngineException e) {
				TestLog
						.debug("[TestCase6a] [execute] Exception caught"
								+ e.getErrorMessage());
				testcasepassed = false;
			}
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
		imgArray = null;
		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			TestLog.debug("IOException caught while closing the file" + e.getMessage());
		}
		System.gc();
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6a] [fileStateChanged] " + file.getName());
		if (!(currentFileName.equals(file.getName()))) {
			currentFileName = file.getName();
			imgArray[imageCount] = new Image(file, gamesengineSuite
					.getUniqueImageId());
			imageCount++;
			TestLog
					.debug("[TestCase6a] [fileStateChanged] The length of the array"
							+ imgArray.length);
		}
	}
	
}
