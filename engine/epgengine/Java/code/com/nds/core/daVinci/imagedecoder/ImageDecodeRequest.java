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
 *  Project Name       :  Krakatoa 2
 *  Task/Module Name   :  
 *  File Name          :  ImageDecodeRequest.java
 *  Author             :   
 *  Originated         :  
 *
 ********************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  ------------------------------------------------------------------------------
 *  $Revision:   1.0
 *
 *******************************************************************************/

package com.nds.core.daVinci.imagedecoder;

/**
 * <p>
 * <code>ImageDecodeRequest</code> is an interface.
 * </p>
 * 
 * <p>
 * <code>ImageDecodeRequest</code> represents async image decode request.
 * </p>
 * 
 */

public interface ImageDecodeRequest extends GraphicsAsyncRequest {
	/**
	 * This method is used to get the request id associated with the request
	 * made by the application.
	 * 
	 * @return int returns the request id
	 */
	public int getRequestId();

	/**
	 * This method is used to get the request status associated with the request
	 * made by the application.
	 * 
	 * @return int returns the request status
	 * 
	 * @see ImageDecoderListener
	 */
	public int getStatus();
}
