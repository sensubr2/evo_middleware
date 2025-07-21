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
 *  File Name               :  TestCase6j.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.collision.CircleCollisionArea;
import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Set the image for a image sprite using setImage,Collision Area should not
 * thrown any exception
 */
public class TestCase6j extends TestCase implements FileListener {

	private CoreFile coreFile1, coreFile2;

	private Image[] imageList = new Image[2];
	private static ImageSprite imgs;

	private int imageCount = 0;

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
			TestLog.debug("[TestCase6j] [execute] " + e.getMessage());
		}

		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		CircleCollisionArea cca = new CircleCollisionArea(5,5,5);

		try {
			imgs.setImage(imageList[imageCount], cca);
			testCasepassed = true;
		} catch (Exception e) {
			TestLog.debug("[TestCase6j] [execute] Caught an exception");
			testCasepassed = false;
		}

		if (testCasepassed) {
			TestLog.debug("[TestCase6j] [execute] Test case passed");
			setResult(PASS);
		} else {
			TestLog.debug("[TestCase6j] [unInit] Test case failed");
			setResult(FAIL);
		}

	}

	public void unInit() {
		
		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
		imgs = null;
		imageList = null;
		System.gc();
	}

	public void fileStateChanged(CoreFile file, int flags) {
		TestLog.debug("[TestCase6j] [fileStateChanged] " + file.getName());

		if (imageCount == 0) {
			imageList[imageCount] = new Image(file, gamesengineSuite.getUniqueImageId());
			imgs = new ImageSprite(imageList[imageCount]);
			imageCount++;
		} else {
			imageList[imageCount] = new Image(file, gamesengineSuite.getUniqueImageId());
			TestLog.debug("[TestCase6j] [fileStateChanged] Set the second image");
		}

	}
}
