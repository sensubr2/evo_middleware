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
 *  File Name               :   AsyncImageDecoderTestCase24.java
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
import com.nds.lang.Runtime;

/*Pass the listner NULL and takes log of CMM memory before and after decode in coreFile*/

public class AsyncImageDecoderTestCase24 extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private ImageDecoder imageDecoder;
	private CoreFile coreFile;
	private Rectangle rectangle;
	int imgWidth = 20;
	int imgHeight = 20;
	private boolean coreFileOpen;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase24] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("black.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		try {
			TestLog.debug("Opening the COREFILE");
			coreFile.open();
			stall(WAIT_TIME);
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
			setResult(FAIL);
		}
		return true;
	}

	public void fileStateChanged(CoreFile file, int flags) {
		if (flags != FileListener.FILE_ACQUIRED) {
			TestLog.debug("File not acquired");
		} else {
			TestLog.debug("File acquired");
			coreFileOpen = true;
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase24] Execute");

		try {
			if (coreFileOpen) {
				TestLog.debug("Decoding the image from the CoreFile");
				TestLog.debug("CMM Memory before decoding is: "
						+ Runtime.getTotalCMM());
				imageDecoder.decode(coreFile, imgWidth, imgHeight, null);
				stall(WAIT_TIME);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e.getMessage());
			setResult(PASS);
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside ImageDecoderListener Invalid callBack: Error");
		setResult(FAIL);
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase24] Uninit");

		TestLog.debug("CMM Memory before decoding is: "
				+ Runtime.getTotalFreeCMM());
		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			coreFile.close();
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
		}
		coreFile = null;
	}
}
