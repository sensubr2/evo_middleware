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
 *  File Name               :   AsyncImageDecoderTestCase43.java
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
import com.nds.core.daVinci.imagedecoder.ImageDecodeRequest;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Check the status when cancelling more than 5 images from the coreFile*/

public class AsyncImageDecoderTestCase43 extends TestCase implements
		FileListener, ImageDecoderListener, AsyncImageDecoderConstants {

	private Canvas dCanvas;
	private CoreFile[] coreFile = new CoreFile[10];
	private Rectangle rectangle;
	private int imgWidth = 100;
	private int imgHeight = 100;
	boolean coreFileOpen;
	private ImageDecoder imageDecoder;
	private ImageDecodeRequest imageObject;
	private boolean imageCancelRequest;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase43] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		dCanvas = new Canvas("VISIBLE_SCREEN", rectangle.x, rectangle.y,
				rectangle.width, rectangle.height);
		coreFile[0] = new CoreFile("black.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[1] = new CoreFile("demosprite.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[2] = new CoreFile("image1.png", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[3] = new CoreFile("Jpeg1.jpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[4] = new CoreFile("Jpeg2.jpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[5] = new CoreFile("Jpeg3.jpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[6] = new CoreFile("Jpeg4.jpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[7] = new CoreFile("news.mpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[8] = new CoreFile("stock.mpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));
		coreFile[9] = new CoreFile("tiger460.mpg", this,
				(FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED));

		try {
			TestLog.debug("Opening the COREFILE's");
			for (int i = 0; i < coreFile.length; i++) {
				coreFile[i].open();
				stall(WAIT_TIME);
			}
		} catch (IOException e) {
			TestLog.debug("Unable to open corefile " + e.getMessage());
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
		TestLog.debug("Inside [AsyncImageDecoderTestCase43] Execute");

		try {
			TestLog.debug("Decoding the image from the CoreFile");
			if (coreFileOpen) {
				for (int i = 0; i < coreFile.length; i++) {
					imageObject = imageDecoder.decode(coreFile[i], imgWidth,
							imgHeight, this);
					if (imageObject != null) {
						TestLog.debug("Cancelling the image request");
						imageObject.cancel();
					}
					stall(WAIT_TIME);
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
		imageCancelRequest = true;
		setResult(FAIL);
	}

	public void unInit() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase43] Uninit");

		if (!imageCancelRequest) {
			TestLog.debug("Cancel of the all images is SUCCESS");
			setResult(PASS);
		}
		if (dCanvas != null) {
			TestLog.debug("Disposing the Canvas");
			dCanvas.dispose();
			dCanvas = null;
		}
		try {
			for (int i = 0; i < coreFile.length; i++) {
				coreFile[i].close();
				coreFile[i] = null;
			}
		} catch (IOException e) {
			TestLog.debug("IOException: " + e.getMessage());
		}
	}
}
