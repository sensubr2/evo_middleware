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
 *  File Name               :   AsyncImageDecoderTestCase45.java
 *  Author                  :   Vijayra
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.AsyncImageDecoder;

import java.awt.Rectangle;
import java.awt.Toolkit;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.imagedecoder.ImageDecoder;
import com.nds.core.daVinci.imagedecoder.ImageDecoderListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*Pass NULL in data in decode(byte[] data, ImageDecoderListener listener)*/

public class AsyncImageDecoderTestCase45 extends TestCase implements
		ImageDecoderListener,AsyncImageDecoderConstants {

	private ImageDecoder imageDecoder;
	private Rectangle rectangle;
	private byte[] data = null;
	boolean coreFileOpen;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside [AsyncImageDecoderTestCase45] Init");

		imageDecoder = ImageDecoder.getInstance();
		rectangle = new Rectangle(Toolkit.getDefaultToolkit().getScreenSize());
		return true;
	}

	public void execute() {
		TestLog.debug("Inside [AsyncImageDecoderTestCase45] Execute");

		try {
			TestLog.debug("Decoding the image from the image data");
			imageDecoder.decode(data, this);
			stall(WAIT_TIME);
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
		TestLog.debug("Inside [AsyncImageDecoderTestCase45] Uninit");
	}
}
