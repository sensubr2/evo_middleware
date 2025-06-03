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
 *  File Name               :  TestCase17m.java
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
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * 
 * Add tiled layers validate the results using contains
 * 
 */
public class TestCase17m extends TestCase implements 
		FileListener {

	private int tileWidth = -1;

	private int tileHeight = -1;

	private final CoreFile[] coreFile = new CoreFile[4];

	private Image tileset1;

	private int count = 0;

	private CoreFile coreFile1;
	
	private CoreFile tilesetFile1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		tileWidth = 50;
		tileHeight = 50;
		return true;
	}


	public void execute() {
		tilesetFile1 = new CoreFile("black.png", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		coreFile1 = new CoreFile("tmap1.MAP", this, FileListener.FILE_ACQUIRED
				| FileListener.FILE_NOT_ACQUIRED);
		try {
			tilesetFile1.open();			
			coreFile1.open();
		} catch (IOException e1) {
			TestLog
					.debug("[TestCase17m] [execute] Exception caught while opening files");
		}
		stall(gamesengineSuite.STALL_TIME);
	}
	
	public void unInit() {
		System.gc();
	}


	public void fileStateChanged(CoreFile cf, int flags) {

		LayerManager currentInstance = LayerManager.getInstance();
		if ((flags & FileListener.FILE_ACQUIRED) == FileListener.FILE_ACQUIRED) {
			System.out.println("got the call back" + cf + " for file "+ cf.getName() + " Flag:" + flags);
			TestLog.debug("IN FILESTATECHANGED:::::" + count);
			coreFile[count++] = cf;

			TiledLayer tiledLayer1 = null;

			if (count == 2) {
				tileset1 = new Image(coreFile[0], gamesengineSuite.getUniqueImageId());
				tiledLayer1 = new TiledLayer(tileWidth, tileHeight, 1, tileset1, coreFile[1],
						false);
				currentInstance.add(tiledLayer1);

				if (tiledLayer1 == null ) {
				TestLog
						.debug("[TestCase17m] [fileStateChanged] Failed to create tiled layer");
					setResult(FAIL);
			} else {
					if (currentInstance.contains(tiledLayer1) ) {
						TestLog
								.debug("[TestCase17m] [fileStateChanged] Sucessfully added tiled layers to the Layer manager");
						setResult(PASS);
					} else {
						TestLog
								.debug("[TestCase17m] [fileStateChanged] Failed to add tiled layer to layer manager");
						setResult(FAIL);
					}
				}
			}
		}
	}

}
