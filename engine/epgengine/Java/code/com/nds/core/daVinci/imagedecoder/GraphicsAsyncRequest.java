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
*  Task/Module Name   :  com.nds.core.daVinci.imagedecoder.
*  File Name          :  GraphicsAsyncRequest.java
*  Author             :  Ruchi Gupta 
*  Originated         :  
*
********************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -----------------------------------------------------------------------------
*  $Revision:   1.0
*
*******************************************************************************/

package com.nds.core.daVinci.imagedecoder;


/**
 * <p>
 * <code> GraphicsAsyncRequest</code> is an interface which represents graphic
 * async request. 
 * </p>
 * 
 */
public interface GraphicsAsyncRequest 
{
    /**
     * Cancel an asynchronous operation.
     * 
     * Releases the resources used by the request and invalidates the request
     * handle.This method must not be called after return from the call-back 
     * that concludes the asynchronous operation.
     * 
     */ 
    public void cancel();
}