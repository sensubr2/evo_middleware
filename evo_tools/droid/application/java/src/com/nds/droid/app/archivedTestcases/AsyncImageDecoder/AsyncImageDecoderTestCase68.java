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
 *  File Name               :   AsyncImageDecoderTestCase68.java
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
import com.nds.core.daVinci.BlitException;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.ImageException;
import com.nds.core.daVinci.imagedecoder.ImageDecodeRequest;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.lang.Runtime;

/*Call the function with big image canvas and cancle the same with cancel request in 
 decode(coreFile cf, ImageDecoderListener listener). See the Heap memory and Canvas memory usage*/

public class AsyncImageDecoderTestCase68 extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private ImageDecoder imageDecoder;
	private CoreFile coreFile;
	private Rectangle rectangle;
	private boolean coreFileOpen;
	private ImageDecodeRequest imageDecodeRequest;
	private boolean cancelRequestFailed;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase68] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		coreFile = new CoreFile("Wikipedia-logo.png", this,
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
			setResult(FAIL);
		} else {
			TestLog.debug("File acquired");
			coreFileOpen = true;
		}
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase68] Execute");

		try {
			if (coreFileOpen) {
				TestLog.debug("Decoding the image from the CoreFile");
				imageDecodeRequest = imageDecoder.decode(coreFile, this);
				stall(WAIT_TIME);
				TestLog.debug("Cancelling the image request");
				if (imageDecodeRequest != null) {
					imageDecodeRequest.cancel();
				}
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: " + e.getMessage());
		} catch (NullPointerException e) {
			TestLog.debug("NullPointerException: " + e.getMessage());
		}
	}

	public void decodeStatus(int status, Canvas canvas, int requestID) {
		TestLog.debug("Inside ImageDecoderListener Invalid callBack: Error");
		cancelRequestFailed = true;
		setResult(FAIL);
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase68] Uninit");

		if (!cancelRequestFailed) {
			TestLog.debug("Cancelled the Request");
			TestLog.debug("CMM Memory before decoding is: "
					+ Runtime.getTotalFreeCMM());
			setResult(PASS);
		}
		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			coreFile.close();
			coreFile = null;
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
		}
	}
}
