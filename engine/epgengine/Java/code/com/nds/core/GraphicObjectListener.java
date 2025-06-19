/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : Krakatoa 2
*  Task/Module Name : com.nds.core.GraphicObjectListener interface
*  File Name        : GraphicObjectListener.java
*  Author           : Will Gibson
*  Originated       : Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   gibsonw  $$Date:   Aug 27 2004 14:52:10  $
*
******************************************************************************/

package com.nds.core;

import com.nds.core.daVinci.Canvas;


/**
 * Listener interface for handling graphic object event notifications. This
 * can be used to trigger the display and removal of subtitle and fingerprint
 * bitmaps.
 */
public interface GraphicObjectListener 
{
	/**
	 * This method is invoked when a graphic object should be displayed on the
     * screen.
	 *
	 * @param   goType  Type of graphic object. The following types of graphic
     *                  object are supported:
     *
     *                  {@link com.nds.core.GraphicObject#GO_TYPE_SUBTITLE},
     *                  {@link com.nds.core.GraphicObject#GO_TYPE_FINGERPRINT}
     *
     * @param   data    &quot;DYNAMIC_MEMORY&quot; Canvas object that holds
     *                  the bitmap data for the graphic object that should be
     *                  displayed.
     *
     * @param   x       X coordinate of graphic object
     *
     * @param   y       Y coordinate of graphic object
	 */
    public void displayGraphicObject(int goType, Canvas data, int x, int y);

    /**
     * This method is invoked when a graphic object should be removed from
     * the screen.
     *
     * @param   data    &quot;DYNAMIC_MEMORY&quot; Canvas object that holds
     *                  the bitmap data for the graphic object that should be
     *                  removed.
     *
     * @param   x       X coordinate of graphic object
     *
     * @param   y       Y coordinate of graphic object
     */
    public void removeGraphicObject(Canvas data, int x, int y);
}
