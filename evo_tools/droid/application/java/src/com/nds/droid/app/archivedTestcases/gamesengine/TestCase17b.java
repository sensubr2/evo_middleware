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
 *  File Name               :  TestCase17b.java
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
import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.sprite.ImageSprite;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Addition of image sprite to the layer manager should not thrown any exception
 * 
 */
public class TestCase17b extends TestCase implements FileListener {

	private ImageSprite imageSprite;

	private boolean testcasepassed = false;

	private Image img;

	public boolean init(String sequenceId, TestCaseParam param) {
		CoreFile coreFile = new CoreFile("image1.png", this,
				FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase17b] [execute] Exception caught while creating image");
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		try {
			LayerManager.getInstance().add(imageSprite);
			if (LayerManager.getInstance().contains(imageSprite)) {
				testcasepassed = true;
			} else {
				testcasepassed = false;
			}
		} catch (GamesEngineException e) {
			TestLog
					.debug("Exception caught while addition of image sprite: Test case failed"
							+ e);
			testcasepassed = false;
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void fileStateChanged(CoreFile corefile, int flags) {

		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			img = new Image(corefile, gamesengineSuite.getUniqueImageId());
			imageSprite = new ImageSprite(img);
		}
	}

	public void unInit() {
		LayerManager.getInstance().remove(imageSprite);
		
		System.gc();
	}

}
