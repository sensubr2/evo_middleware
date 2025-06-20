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
*  Task/Module Name    :  com.nds.core.daVinci.AnimatedImageHandler.java
*  File Name           :  AnimatedImageHandler.java.java
*  Author              :  Amit Sharma
*  Originated          :  9th April 2006
*  Description         :  This file contains the object implementation of Listener
*                         for the Callback from the core for Animated image.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

package com.nds.core.daVinci;

import java.util.Vector;

/**
 * This class provides support for adding and removing image listeners.
 */
public final class AnimatedImageHandler
{
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_START_ND]//
    private static Vector listen = new Vector();
    private static ImageHandler iMgH = null;

    static
    {
        iMgH = new ImageHandler();
    }

    /**
    * Adds the image listener for future notifications. This function would enable the application
    * to receive a notification when state of an image changes.
    *
    * @param AnimatedImageListener animatedImageListener object.
    *
    * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
    *
    * @see com.nds.core.daVinci.Canvas#blit(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode)
    *
    */
    public static void addImageListener(AnimatedImageListener animatedImageListener)
    {
        if( (listen.indexOf(animatedImageListener) == -1) && (animatedImageListener != null) )
        {
            if(listen.size() == 0)
            {
                nativeInstallAnimatedImageListener(iMgH);
            }
            listen.addElement(animatedImageListener);
        }
    }

    /**
    * Removes the image listener object. This function would enable the application to remove a
    * listener that was added for receiving events related to animated images.
    *
    * @param AnimatedImageListener animatedImageListener object of Interface.
    *
    * @see com.nds.core.daVinci.AnimatedImageListener#imageStateChanged(int imageTAG, int state)
    *
    * @see com.nds.core.daVinci.Canvas#blit(Canvas source, int sx1, int sy1, int sx2, int sy2, int dx1, int dy1, int dx2, int dy2, int param1, int blitMode)
    *
    */

    public static void removeImageListener(AnimatedImageListener animatedImageListener)
    {
        if( listen.indexOf(animatedImageListener) != -1)
        {
            listen.removeElement(animatedImageListener);
            if(listen.size() == 0)
            {
                nativeInstallAnimatedImageListener(null);
            }
        }
    }

    private static class ImageHandler
    {
        public void callbackMethod( int imageTAG , int state)
        {
            for(int i = 0; i < listen.size(); i++)
            {
            	final AnimatedImageListener lst = (AnimatedImageListener)listen.elementAt(i);
                if(lst != null)
                {
                    lst.imageStateChanged(imageTAG, state);
                }
            }
        }
    }

    /************************************************************/
    /***                 Native function                     ****/
    /************************************************************/

    private native static void nativeInstallAnimatedImageListener (ImageHandler iH);

    /************************************************************/
	//[FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION_END]//
}




