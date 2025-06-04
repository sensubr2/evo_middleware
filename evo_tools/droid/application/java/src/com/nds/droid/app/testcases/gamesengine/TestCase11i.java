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
 *  File Name               :  TestCase11i.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.daVinci.Canvas;
import com.nds.core.gamesengine.GamesEngineException;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Invoke the get tile API of a tiled layer should not thrown any exception and
 * the retrieved canvas should not be null
 */
public class TestCase11i extends TestCase implements FileListener {

	private TestCaseParam tc = null;

	private boolean testcasepassed = false;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private CoreFile coreFile1;

	private final int[] iTileMap = { 6, 4 };

	private int row, column = 0;

	private byte[] byteTileSet = null;

	private Image tileset;

	private TiledLayer tiledlayer1;

	private int newRowPosition;

	private int newColumnPosition;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		tileWidth = 32;
		tileHeight = 32;
		row = 2;
		column = 1;
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		newRowPosition = ParameterExtractor.getIntParamValue(tc,
				"newRowPosition");
		newColumnPosition = ParameterExtractor.getIntParamValue(tc,
				"newColumnPosition");

		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase11i] [execute] Exception caught while performing opening "
							+ "a core file");
		}
		stall(gamesengineSuite.STALL_TIME);
		return true;
	}

	public void execute() {
		try {

			tiledlayer1.setTile(newRowPosition, newColumnPosition, 0);
			Canvas retrievedCanvas = tiledlayer1.getTile(0);

			if (retrievedCanvas != null) {
				testcasepassed = true;
			} else {
				testcasepassed = false;
			}

		} catch (GamesEngineException e) {
			testcasepassed = false;
			TestLog.debug("[TestCase11i] [fileStateChanged] Exception "
					+ "caught while creating tile layer");
			TestLog.debug("AFTER CREATING..."
					+ Runtime.getRuntime().freeMemory());
		}

		if (testcasepassed) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void fileStateChanged(CoreFile cf, int flags) {

		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			TestLog.debug("cf.length():" + cf.length());
			byteTileSet = new byte[(int) cf.length()];
			try {
				cf.read(byteTileSet, 0, byteTileSet.length);
			} catch (IOException e) {
				TestLog.debug("[TestCase11i] [fileStateChanged] "
						+ "Exception caught while reading a file");
				testcasepassed = true;
			}
			tileset = new Image(byteTileSet, gamesengineSuite.getUniqueImageId());
			tiledlayer1 = new TiledLayer(row, column, tileWidth, tileHeight, 0,
					tileset, iTileMap, false);

		}
	}

	public void unInit() {
		tiledlayer1 = null;
		tileset = null;
		try {
			coreFile1.close();
		} catch (IOException e) {
			TestLog.debug("[TestCase11i] [unInit] IOException");
		}
		System.gc();
	}

}
