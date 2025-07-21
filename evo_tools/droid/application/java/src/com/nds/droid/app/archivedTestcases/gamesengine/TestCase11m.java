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
 *  File Name               :  TestCase11m.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Perform lock to view port operation on tiled layer should not throw any
 * exception
 */
public class TestCase11m extends TestCase implements FileListener {

	private int tileWidth = -1;

	private int tileHeight = -1;

	private CoreFile coreFile1;

	private final int[] iTileMap = { 6, 4 };

	private int row, column = 0;

	private byte[] byteTileSet = null;

	private Image tileset;

	private TiledLayer tiledlayer1;

	private int newPositionx;

	private int nowPositionY;

	public boolean init(String sequenceId, TestCaseParam param) {
		tileWidth = 32;
		tileHeight = 32;
		row = 2;
		column = 1;
		coreFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		newPositionx = ParameterExtractor.getIntParamValue(param, "Xposition");
		nowPositionY = ParameterExtractor.getIntParamValue(param, "Yposition");
		try {
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase11m] [execute] Exception caught while performing opening "
							+ "a core file");
		}
		stall(gamesengineSuite.STALL_TIME);

		return true;
	}

	public void execute() {

		try {
			tiledlayer1.lockToViewPort();
		} catch (Exception e) {
			setResult(FAIL);
			TestLog.debug("[TestCase11m] [fileStateChanged] Exception "
					+ "caught while creating tile layer");
			TestLog.debug("AFTER CREATING..."
					+ Runtime.getRuntime().freeMemory());
		}

		
		tiledlayer1.move(newPositionx, nowPositionY);

		TestLog.debug("[TestCase11m] [fileStateChanged]  Xposition "
				+ tiledlayer1.getOffsetX() + "Yposition "
				+ tiledlayer1.getOffsetY());

		if (tiledlayer1.getOffsetX() == 0 && tiledlayer1.getOffsetY() == 0 ) {
			TestLog
					.debug("[TestCase11m] [execute] Lock to view port operation succesful");
			setResult(PASS);
		} else {
			TestLog
					.info("[TestCase11m] [execute] Fail to perform lock to view port operation");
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
				TestLog.debug("[TestCase11m] [fileStateChanged] "
						+ "Exception caught while reading a file");
			setResult(FAIL);
			}
			tileset = new Image(byteTileSet, gamesengineSuite
					.getUniqueImageId());
			tiledlayer1 = new TiledLayer(row, column, tileWidth, tileHeight, 0,
					tileset, iTileMap, false);
		}
	}

	public void unInit() {
		
		try {
			coreFile1.close();
		} catch (IOException e) {
			e.printStackTrace();
		}
		
		tiledlayer1 = null;
		tileset = null;
		System.gc();
	}

}
