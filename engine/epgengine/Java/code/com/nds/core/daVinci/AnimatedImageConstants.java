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
*  Task/Module Name    :  com.nds.core.daVinci.AnimatedImageConstants Interface.
*  File Name           :  AnimatedImageConstants.java
*  Author              :  Amit Sharma
*  Originated          :  9th April 2006
*  Description         :  This file contains the Constants used for
*                         Animated Image.        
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
 * This is an interface that defines animated image related constants.
 * </p>
 *
 */ 

public interface AnimatedImageConstants
{
    /*
     * Following notification are used when the Canvas Blit operation has success fully returns non zero imageTAG to application.
     * The HandleImageOperation function would be carrying these imageOperations as imageOperatinID parameter in the canvas class.
     * and the corresponding Image object will be shown/Hidden/started/stopped/animated_once/destroyed accordingly.
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     * 
     * @see com.nds.core.daVinci.Canvas#blit(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode)
     *
     */ 

    /**
     * This flag is used for performing show operation. First frame of the Animated Image.will be shown  
     * 
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG) 
     *
     */
     public static final byte OPERATION_SHOW = 1;

    /**
     * This flag is used for performing hide operation. Animated Image.will be hidden.
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     *
     */
     public static final byte OPERATION_HIDE = 2;

    /**
     * This flag is used for performing start animation operation. Animated Image.will be started.
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     *
     */
     public static final byte OPERATION_START = 3;

    /**
     * This flag is used for performing stop animation operation. Animated Image.will be stopped.
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     *
     */
     public static final byte OPERATION_STOP = 4;

    /**
     * This flag is used for performing destroy animation operation. Animated Image.will be destroyed
     * Permanently.  
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     *
     */
     public static final byte OPERATION_DESTROY = 5;

    /**
     * This flag is used for performing animate-once animation operation. It is used to Animate the 
     * image for one cycle, that is, it will start the animation and stops when all the frames 
     * of the given image is displayed once.
     *
     * @see com.nds.core.daVinci.Canvas#handleImageOperations(byte imageOperationID, int imageTAG)
     *
     */
     public static final byte OPERATION_ANIMATE_ONCE = 6;


    /*********************************************************************************************/

    
    /*
     * Following notifications used when Core notifies application when the Animated Image decode operation
     * has successfully completed its task OR Application user want to know the ImageStatus that carried out
     * to the corresponding Image object.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     *
     * @see com.nds.core.daVinci.Canvas#blit(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode)
     *
     */
    
    /**
     * This notification is sent to the application when an error occurs during image processing.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     *
     */
     public static final int STATUS_DECODE_ERROR = 1;
    
    /**
     * This notification is sent to the application until the animated image is shown.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     *
     */
     public static final int STATUS_INITIALISED = 2;
    
    /**
     * This notification is sent to the application until start animation operation is performed.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     *
     */
     public static final int STATUS_SHOWN = 3;
     
    /**
     * This notification is sent to the application when  the animated image is successfully hidden.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     *
     */
     public static final int STATUS_HIDDEN = 4;
    
    /**
     * This notification is sent to the application when an image starts animating.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     *
     */
     public static final int STATUS_STARTED = 5;

    /**
     * This notification is sent to the application when an image stops animating.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)
     *
     */
     public static final int STATUS_STOPPED = 6;
    
    /**
     * This notification is sent to the application when an image is destroyed.
     * It notifies that the image is released and the imageTAG can no longer be used.
     *
     * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
     *
     * @see com.nds.core.daVinci.Canvas#getImageStatus(int imageTAG)            
     *
     */
     public static final int STATUS_DESTROYED = 7;


	/**
     * This variable is used for handling exception. For repeated operation it will throw exception.
     *
     * @see com.nds.core.daVinci.ImageException(int exceptionId)
     *
     */
	public static final int REPEATED_OPERATION = 0x0000FF2B;

	/**
     * This variable is used for handling exception. For invalid sequence it will throw exception.
     *
     * @see com.nds.core.daVinci.ImageException(int exceptionId)
     *
     */
	public static final int INVALID_OPERATION_SEQUENCE = 0x0000FF2A;
}