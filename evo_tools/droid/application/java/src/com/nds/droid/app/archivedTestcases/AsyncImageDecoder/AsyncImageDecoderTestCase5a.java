/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   AsyncImageDecoder
 *  File Name               :   AsyncImageDecoderTestCase5a.java
 *  Author                  :   Vijayra
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AsyncImageDecoder;

import java.awt.Rectangle;
import java.awt.Toolkit;
import java.io.IOException;
import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Check for the notification by decoding a image of invalid width from the coreFile*/

public class AsyncImageDecoderTestCase5a extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private ImageDecoder imageDecoder;
	private CoreFile coreFile;
	private Rectangle rectangle;
	private int imgWidth = -1;
	private int imgHeight = 100;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase5a] Init");

		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		imageDecoder = ImageDecoder.getInstance();
		try {
			coreFile = new CoreFile(
					"black.png",
					this,
					(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
			dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
					rectangle.width, rectangle.height);
			TestLog.debug("Opening the File");
			coreFile.open();
			stall(WAIT_TIME);
			
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e);
		} catch (IOException e) {
			TestLog.debug("IOException: " + e);
		}
		return true;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		if (flags != FileListener.FILE_ACQUIRED) {
			TestLog.debug("File not acquired");
			setResult(FAIL);
		} else {
			TestLog.debug("File acquired");
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase5a] Execute");
		try {
			TestLog.debug("Decoding the image from the CoreFile");
			imageDecoder.decode(coreFile, imgWidth, imgHeight, this);
			stall(WAIT_TIME);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e);
			setResult(PASS);
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside ImageDecoderListener Invalid callBack: Error");
		setResult(FAIL);
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase5a] Uninit");

		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			coreFile.close();
			coreFile = null;
		} catch (IOException e) {
			TestLog.debug("IOException: " + e);
		}
	}
}
