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
 *  File Name               :  TestCase11p.java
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
 * Perform set tileset on tiled layer should not thrown any exception
 */
public class TestCase11p extends TestCase implements CollisionListener,
		FileListener {
	TestCaseParam tc = null;

	boolean testcasepassed = false;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private int setWidth, setHeight = 0;

	private CoreFile coreFile1, coreFile2;

	private final CoreFile[] cfArray = { coreFile1, coreFile2 };

	private Image tileset;

	private int testCaseType = -1;

	private int count = 0;

	private TiledLayer tiledLayer1 = null;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		tileWidth = 32;
		tileHeight = 32;
		testCaseType = ParameterExtractor.getIntParamValue(tc, "testcasetype");
		setWidth = ParameterExtractor.getIntParamValue(tc, "setWidth");
		setHeight = ParameterExtractor.getIntParamValue(tc, "setHeight");
		return true;
	}

	public void execute() {
		coreFile1 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("tmap1.MAP", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e1) {
			e1.printStackTrace();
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
				cfArray[count++] = cf;
				TestLog.debug("IN FILESTATECHANGED:::::" + count);
			} catch (Exception e) {
				TestLog.debug("LOG..." + e);
			}
			if (count == 2) {
				TestLog.debug("COUNT::::" + count + cfArray[0] + cfArray[1]);
				TestLog.debug("BEFORE CREATING"
						+ Runtime.getRuntime().freeMemory());
				tileset = new Image(cfArray[0], gamesengineSuite
						.getUniqueImageId());
				tiledLayer1 = new TiledLayer(tileWidth, tileHeight, 0, tileset,
						cfArray[1], false);
				if (testCaseType == 1) {
					try {
						tileset = new Image(cfArray[0], gamesengineSuite
								.getUniqueImageId());
						tiledLayer1.setTileset(tileset, setWidth, setHeight);
						testcasepassed = true;
					} catch (GamesEngineException e) {
						testcasepassed = false;
						TestLog.debug("AFTER CREATING..."
								+ Runtime.getRuntime().freeMemory());
						TestLog.debug("LOG...." + e);
					}
				} else {
					TestLog.debug(":::::" + setWidth + setHeight);
					try {
						tileset = new Image(cfArray[0], gamesengineSuite
								.getUniqueImageId());
						tiledLayer1.setTileset(tileset, setWidth, tileHeight);
						testcasepassed = false;

					} catch (Exception e) {
						testcasepassed = true;
						TestLog.debug("AFTER CREATING..."
								+ Runtime.getRuntime().freeMemory());
						TestLog.debug("LOG...." + e);
					}
				}
				LayerManager.getInstance().add(tiledLayer1);
			}

			if (testcasepassed) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}

		}
		TestLog.debug("IN FILESTATECHANGED:::bfr notify::");
		notify();
	}

	public void unInit() {
		System.gc();
		try {
			coreFile1.close();
			coreFile2.close();
		} catch (IOException e) {
			TestLog.debug("[TestCase11p] [unInit] IOException ");
		}

	}

}
