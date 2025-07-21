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
 *  File Name               :  TestCase11b.java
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
import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.core.gamesengine.collision.CollisionListener;
import com.nds.core.gamesengine.sprite.Sprite;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Create a tiled layer object using empty constructors should not thrown any
 * exception
 * 
 */
public class TestCase11b extends TestCase implements CollisionListener,
		FileListener {

	private TestCaseParam tc = null;

	private boolean testCasepassed = false;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private CoreFile coreFile1, coreFile2;

	private final CoreFile[] coreFileArray = { coreFile1, coreFile2 };

	private Image tileset;

	private int testCaseType = -1;

	private int count = 0;

	private TiledLayer tl = null;

	

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		tileWidth = ParameterExtractor.getIntParamValue(tc, "tileWidth");
		tileHeight = ParameterExtractor.getIntParamValue(tc, "tileHeight");
		testCaseType = ParameterExtractor.getIntParamValue(tc, "testcasetype");
		return true;
	}

	public void execute() {
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("tmap1.MAP", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase11b] [execute] Exception caught while opening a file");
		}
		stall(gamesengineSuite.STALL_TIME);
	}

	public void onCollision(Sprite[] spr) {
		spr[0].getCollisionResult();
		spr[1].getCollisionResult();

	}

	public void fileStateChanged(CoreFile cf, int flags) {
		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			try {
				TestLog.debug("CF:::" + cf.available());
			} catch (IOException e1) {
				TestLog
						.debug("[TestCase11b] [fileStateChanged] Exception caught while performing file opeartion");
			}
			coreFileArray[count++] = cf;
			TestLog.debug("IN FILESTATECHANGED:::::" + count);

			if (count == 2) {

				TestLog.debug("COUNT::::" + count + coreFileArray[0]
						+ coreFileArray[1]);
				TestLog.debug("Freeing memory"
						+ Runtime.getRuntime().freeMemory());

				if (testCaseType == 1) {
					try {
						tileset = new Image(coreFileArray[0], gamesengineSuite.getUniqueImageId());
						tl = new TiledLayer(tileWidth, tileHeight, 0, tileset,
								coreFileArray[1], false);
						
						testCasepassed = true;
					} catch (GamesEngineException e) {
						TestLog.debug("AFTER CREATING..."
								+ Runtime.getRuntime().freeMemory());
						TestLog
								.debug("[TestCase11b] [fileStateChanged] Exception caught whiler creating tiled layer");
					}
				} else {
					try {
						tileset = new Image(coreFileArray[0], 5);
						tl = new TiledLayer(tileWidth, tileHeight, 0, tileset,
								coreFileArray[1], false);
					} catch (GamesEngineException e) {
						testCasepassed = true;
						TestLog.debug("AFTER CREATING..."
								+ Runtime.getRuntime().freeMemory());
						TestLog
								.debug("[TestCase11b] [fileStateChanged] Exception caught while creating tiled la"
										+ "yers with negative: Test cae passed");
					}
					LayerManager.getInstance().add(tl);
				}
			}

			if (testCasepassed) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		}
	}

	public void unInit() {
		try {
			coreFile1.close();
			coreFile2.close();
		}catch(IOException e){
			TestLog.debug("IOException caught while closing a core file");
		}
		System.gc();
		tl = null;
	}

}
