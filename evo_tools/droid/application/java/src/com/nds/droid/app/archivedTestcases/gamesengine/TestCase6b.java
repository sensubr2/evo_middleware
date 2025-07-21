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
 *  File Name               :  TestCase6b.java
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
 * validate the elements of the sequence associated with the image
 * 
 * 
 */
public class TestCase6b extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;
	private Image[] imgArray = new Image[2];
	private int imageCount = 0;
	private String currentFileName = "";
	private boolean testCasepassed = true;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("[TestCase6b] [init] Executing TestCase 6b");
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);

		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e) {
			TestLog.debug("[TestCase6b] [execute] " + e.getMessage());
			testCasepassed = false;
		}

		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		ImageSprite imgs = null;
		if (imageCount == 2) {
			int initialSequence[] = { 1, 2 };
			imgs = new ImageSprite(imgArray);
			try {
				imgs.setSequence(initialSequence);
			} catch (GamesEngineException e) {
				testCasepassed = false;
				TestLog.debug("[TestCase6b] [execute] " + e.getMessage());
			}
			int retrievedSequence[] = imgs.getSequence();
			if (retrievedSequence.length == initialSequence.length) {

				for (int currentElement = 0; currentElement < retrievedSequence.length; currentElement++) {
					TestLog.debug("[TestCase6b] [execute] The element "
							+ currentElement + "th element"
							+ retrievedSequence[currentElement]);

					if (retrievedSequence[currentElement] != (initialSequence[currentElement] % (initialSequence.length))) {
						TestLog
								.debug("[TestCase6b] [execute] retrieved sequence elements"
										+ retrievedSequence[currentElement]
										+ "Intial sequence"
										+ initialSequence[currentElement]);
						testCasepassed = false;
						break;
					}
				}
			} else {
				TestLog
						.debug("[TestCase6b] [execute] The lengths of the sequence "
								+ "does not match after and before setSequence and getSequence are not equal");
				testCasepassed = false;
			}
		}

		if (testCasepassed) {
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
			TestLog.debug("IOException caught while closing the file"
					+ e.getMessage());
		}
		System.gc();
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6b] [fileStateChanged] " + file.getName());
		if (!(currentFileName.equals(file.getName()))) {
			currentFileName = file.getName();
			imgArray[imageCount] = new Image(file, gamesengineSuite
					.getUniqueImageId());
			imageCount++;
		}

	}
}
