/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTV Engine
*  Task/Module Name    :  com.nds.core.daVinci.AnimatedImageListener Interface
*  File Name           :  AnimatedImageListener.java
*  Author              :  Amit Sharma
*  Originated          :  9th April 2006
*  Description         :  This file contains Interface to listen over callback
*                         for Animated image.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

package com.nds.core.daVinci;

/**
 * <p>
 * This is an interface provided to the application developer for getting
 * notifications related to animated images.
 * </p>
 *
 */
public interface AnimatedImageListener
{
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    /**
     * This method is called when the state of the animated image changes.
     *
     * Status codes are as mentioned below.
     *
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_DECODE_ERROR
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_DESTROYED
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_HIDDEN
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_INITIALISED
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_SHOWN
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_STARTED
     * @see com.nds.core.daVinci.AnimatedImageConstants#STATUS_STOPPED
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     *
     ** @see com.nds.core.daVinci.Canvas#blit(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode)
     *
     */
     public void imageStateChanged( int imageTAG, int state);
//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}