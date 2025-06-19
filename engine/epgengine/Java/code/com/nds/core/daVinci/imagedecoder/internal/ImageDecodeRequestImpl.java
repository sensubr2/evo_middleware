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
*  Project Name         :  Krakatoa 2
*  Task/Module Name     :  
*  File Name            :  ImageDecoderRequestImpl.java
*  Author               :  Ruchi Gupta
*  Originated           :  
*
********************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -----------------------------------------------------------------------------
*  $Revision:   1.0
*
*******************************************************************************/

package com.nds.core.daVinci.imagedecoder.internal;

import com.nds.core.daVinci.imagedecoder.* ;
import java.util.Hashtable;

/**
 * <p>
 * <code>ImageDecodeRequestImpl</code> is an implementation class.
 * </p>
 * 
 * <p>
 * <code>ImageDecodeRequestImpl</code>Implements the <code>ImageDecodeRequest
 * </code>interface .
 *
 * It represents a pending asynchronous request. Any method that starts an 
 * asynchronous operation receives a handle to a newly create request object. 
 * The request object is automatically deleted when the asynchronous operation 
 * completes, just before the callback function is called. The client can cancel
 * the operation by calling the cancel method at any time before the callback 
 * listener method is called. It is possible for the cancel request and the 
 * call-back to cross-over, in this case , the call-back is  still called, and 
 * the client has the responsibility of discarding any object delivered by the 
 * call-back.
 * </p>
 */

public class ImageDecodeRequestImpl  implements ImageDecodeRequest 
{
    private int OK = 1;
    
	/* Unique identifier for the asynchronous image decode request */
	private int requestId;

	/* Image decode request status */
	private int requestStatus;
    
	/*
	 * Native method to cancel an image decode request
	 * 
	 * @param requestId Unique identifier for the cancel request
	 */
	private static native int imageDecodeRequestCancel(int requestId);

	public ImageDecodeRequestImpl(int requestId) {
		this.requestId = requestId;
		/* Default Image decode request is Async. so status is 'pending' */
		this.requestStatus = ImageDecoderListener.PENDING;
	}

	public ImageDecodeRequestImpl(int requestId, int status) {
		this.requestId = requestId;
		this.requestStatus = status;
	}

    /*
     * Cancel an image decode request operation. 
     * Releases the resources used by the request and invalidates the request 
     * handle.If the request has already completed, this method must not be 
     * called. 
     */     
	public synchronized void cancel() {
		if (imageDecodeRequestCancel(requestId) == OK) {
			final Hashtable requestMapTable = ImageDecoder.getInstance()
					.getRequestMapTable();
			final Hashtable imageDecodeRequestMapTable = ImageDecoder
					.getInstance().getImageDecodeRequestMapTable();
			Integer key = new Integer(requestId);

			/* Remove the corresponding entry from map table */
			if(requestMapTable != null){
		         requestMapTable.remove(key);
			}

			/*
			 * Remove the corresponding entry from Image decode request map
			 * table
			 */
			if(imageDecodeRequestMapTable != null){
		         imageDecodeRequestMapTable.remove(key);
			}
		}
	}

	/*
	 * This method is used to get the request id associated with the request
	 * made by the application.
	 */
	public int getRequestId() {
		return this.requestId;
	}

	/*
	 * This method is used to get the request status associated with the request
	 * made by the application.
	 */
	public int getStatus() {
		return this.requestStatus;
	}

	/*
	 * This method is used to set the request status associated with the request
	 * made by the application.
	 */
	public void setStatus(int status) {
		this.requestStatus = status;
	}
}
