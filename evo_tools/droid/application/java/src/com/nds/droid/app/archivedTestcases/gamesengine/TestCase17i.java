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
 *  File Name               :  TestCase17i.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.gamesengine;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.gamesengine.Image;
import com.nds.core.gamesengine.LayerManager;
import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Add tiled layers and remove all the layers using removeAll(). Validate the
 * results using contains
 * 
 */
public class TestCase17i extends TestCase implements 
		FileListener {

	private TestCaseParam tc = null;

	private int tileWidth = -1;

	private int tileHeight = -1;

	private final CoreFile[] coreFile = new CoreFile[4];

	private Image tileset1, tileset2;

	private int count = 0;

	private CoreFile coreFile1;
	
	private CoreFile coreFile2;

	private CoreFile tilesetFile1;
	
	private CoreFile tilesetFile2;

	public boolean init(String sequenceId, TestCaseParam param) {
		tc = param;
		tileWidth = ParameterExtractor.getIntParamValue(tc, "tileWidth");
		tileHeight = ParameterExtractor.getIntParamValue(tc, "tileHeight");
		ParameterExtractor.getIntParamValue(tc, "tileType");
		return true;
	}


	public void execute() {
		tilesetFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		tilesetFile2 = new CoreFile("image1.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile1 = new CoreFile("tmap1.MAP", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile2 = new CoreFile("tmap2.MAP", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			tilesetFile1.open();			
			tilesetFile2.open();
			coreFile1.open();
			coreFile2.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase17i] [execute] Exception caught while opening files");
		}
		stall(gamesengineSuite.STALL_TIME);
	}
	
	public void unInit() {
		tileset1 = tileset2 = null;
		System.gc();
	}


	public void fileStateChanged(CoreFile cf, int flags) {

		LayerManager currentInstance = LayerManager.getInstance();
		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			System.out.println("got the call back" + cf + " for file "+ cf.getName() + " Flag:" + flags);
			TestLog.debug("IN FILESTATECHANGED:::::" + count);
			coreFile[count++] = cf;

			TiledLayer tiledLayer1 = null;
			TiledLayer tiledLayer2 = null;
			System.out.println("core array created" + count);

			if (count == 4) {
				tileset1 = new Image(coreFile[0], gamesengineSuite.getUniqueImageId());
				tileset2 = new Image(coreFile[1], gamesengineSuite.getUniqueImageId());
				tiledLayer1 = new TiledLayer(tileWidth, tileHeight, 1, tileset1, coreFile[2],
						false);
				tiledLayer2 = new TiledLayer(tileWidth, tileHeight, 1, tileset2, coreFile[3],
						false);
				currentInstance.add(tiledLayer1);
				currentInstance.add(tiledLayer2);

				if (tiledLayer1 == null || tiledLayer2 == null) {
				TestLog
						.debug("[TestCase17i] [fileStateChanged] Failed to create tiled layer");
					setResult(FAIL);
			} else {
					currentInstance.removeAllLayers();
					if (currentInstance.contains(tiledLayer1)
							|| currentInstance.contains(tiledLayer2)) {
						TestLog
								.debug("[TestCase17i] [fileStateChanged] The remove operation failed. Test case failed");
						setResult(FAIL);
					} else {
						TestLog
								.debug("[TestCase17i] [fileStateChanged] Sucessfully removed all "
										+ "the tiled layers. Test case passed");
						setResult(PASS);
					}
				}
			}
		}
	}

}
