/* *****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        :  MHCore - Evolution
*  Task/Module Name    :  com.nds.core.davinci.imagedecoder.ImageDecoderListener  
*                         object implementation
*  File Name           :  ImageDecoderListener .java
*******************************************************************************/

package com.nds.core.daVinci.imagedecoder;

import com.nds.core.daVinci.Canvas;

/**
 * <p>
 * <code>ImageDecoderListener</code> is an interface for reporting status of an
 * image decode with the canvas on which it has been decoded.It also returns the
 * unique requestId to keep track which notification corresponds to which
 * request.
 * </p>
 * 
 */

public interface ImageDecoderListener {
	/**
	 * Decoding of the image is a success.
	 */
	final public static int SUCCESS = 0;

	/**
	 * Decoding of the image is a failure.
	 */
	final public static int FAILURE = 1;

	/**
	 * Decoding of the image is a asynchronus, application has to wait for
	 * another callback for same request.
	 */
	final public static int PENDING = 2;

	/**
	 * When an image decoding operation that was being monitored has completed,
	 * this method is invoked.
	 * 
	 * @param status
	 *            See below for the status codes.
	 *            <table border="1">
	 *            	<thead>
	 *            		<tr>
	 *            			<th align="left">Status Code</th>
	 *            			<th align="left">Description</th>
	 *            		</tr>
	 *            	</thead>
	 *            	<tr>
	 *            		<td>0</td>
	 *            		<td>Decoding SUCCESS</td>
	 *            	</tr>
	 *            	<tr>
	 *            		<td>1</td>
	 *            		<td>Decoding FAILED.</td>
	 *            	</tr>
	 *            	<tr>
	 *            		<td>2</td>
	 *            		<td>Decoding PENDING.</td>
	 *            	</tr>
	 *            </table>
	 *@param canvas
	 *            canvas on which image has been decoded.
	 *@param requestID
	 *            Unique identifier for the asynchronous image decode request.
	 * 
	 */
	public void decodeStatus(int status, Canvas canvas, int requestID);
}
 
