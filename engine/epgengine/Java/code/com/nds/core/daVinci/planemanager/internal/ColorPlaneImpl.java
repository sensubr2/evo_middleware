/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*  
*  File Name       :ColorPlane.java
*  Description     :class to craete a davinci color plane.
*  Module/Component: DV3
*  Author          : shailesh alva
*  Date            : 12-12-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
package com.nds.core.daVinci.planemanager.internal;

import java.awt.Color;
import java.awt.Dimension;
import java.awt.Point;

import com.nds.core.daVinci.planemanager.ColorPlane;

/** 
 * Class implementing the SurfacePlane interface.
 * Objects of this class represent a plane, that doesn't have a physical memory. 
 * However, the entire plane is filled with the specified color. The color can be visible or invisible, depending on the alpha value in the color.
 * Further the globalAlpha value is applied on the plane to further control the transparency of the plane 
 * Default composition mode is {@link  com.nds.core.daVinci.planemanager.ColorPlane#COMPOSITION_MODE_SHADE}.
 */

public class ColorPlaneImpl extends PlaneImpl implements ColorPlane{

        private Color color;
        private int compositionMode;
        private boolean isPlaneFreezable = false;
        private native  int natCreate(String name, int x, int y, int zIndex, int width , int height ,  int globalAlpha, int color, boolean visibility, int compositionMode);
        private native void natSetColor(int color, int planeID);
        private native void natFreeze(int planeID);
        private native void natUnFreeze(int planeID);
        private native void natMakeFreezable(int planeID, boolean enable);
        
        public  ColorPlaneImpl(final Point location, final int zIndex, final Dimension dimension, final int globalAlpha, final Color color, final boolean visibility, final boolean freezable) {
            super(location, zIndex, dimension,  globalAlpha, visibility); 
            setID(natCreate(getName(), location.x , location.y, zIndex, dimension.width, dimension.height,  globalAlpha, color.getRGB(), visibility, COMPOSITION_MODE_SHADE));
            this.color = color;
            this.compositionMode = COMPOSITION_MODE_SHADE;   /* default mode - Shade */
        if (freezable == true)
            {
                this.makeFreezable(true);
            }
        }
        public  ColorPlaneImpl(final Point location, final int zIndex, final Dimension dimension, final int globalAlpha, final Color color, final boolean visibility, final boolean freezable, final int compositionMode) {
            super(location, zIndex, dimension,  globalAlpha, visibility); 
            setID(natCreate(getName(), location.x , location.y, zIndex, dimension.width, dimension.height, globalAlpha, color.getRGB(), visibility, compositionMode));
            this.color = color;
            this.compositionMode = compositionMode;
            if (freezable == true)
            {
                this.makeFreezable(true);
            }
        }
        
        public Color getColor() {
            return color;
        }
        
        public void setColor(final Color color) {
            natSetColor(color.getRGB(), getID());
            this.color = color;
        }
        public void freeze() {
            if (isPlaneFreezable == true)
            {
                natFreeze(this.getID());
            }
            else
            {
                throw new IllegalStateException("Freeze functionality not enabled. Call makeFreezable(true) to enable");
            }
        }
        public void unFreeze() {
            if (isPlaneFreezable == true)
            {
                natUnFreeze(this.getID());
            }
            else
            {
                throw new IllegalStateException("Freeze functionality not enabled. Call makeFreezable(true) to enable");
            }
        }
        public void makeFreezable(final boolean enable) {
            if (isPlaneFreezable != enable)
            {
                natMakeFreezable(this.getID(), enable);
                isPlaneFreezable = enable;
            }        
        }
        public boolean isFreezable() {
            return isPlaneFreezable;
        }
}
