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
*  File Name       :SurfacePlane.java
*  Description     :class to craete a davinci memory plane.
*  Module/Component: DV3
*  Author          : shailesh alva
*  Date            : 25-10-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
package com.nds.core.daVinci.planemanager.internal;

import com.nds.core.daVinci.planemanager.SurfacePlane;
import  java.awt.Dimension;
import  java.awt.Point;
import java.lang.IllegalStateException;
import com.nds.core.daVinci.Canvas;

public class SurfacePlaneImpl extends PlaneImpl implements SurfacePlane {

    private boolean isPlaneFreezable = false;
    private native  int natCreate(String name, int x, int y, int zIndex, int width , int height, int globalAlpha, boolean visibility);
    private native void natFreeze(int planeID);
    private native void natUnFreeze(int planeID);
    private native void natMakeFreezable(int planeID, boolean enable);

    public  SurfacePlaneImpl(final Point location, final int zIndex, final Dimension dimension, final int globalAlpha, final boolean visibility, final boolean freezable) {
        super( location, zIndex, dimension, globalAlpha, visibility);
        int id;
        try
        {
            id = natCreate(getName(), location.x, location.y, zIndex, dimension.width, dimension.height, globalAlpha, visibility);
        }
        catch(OutOfMemoryError e)
        {
            System.gc();
            id = natCreate(getName(), location.x, location.y, zIndex, dimension.width, dimension.height, globalAlpha, visibility);
        }
        setID(id);       
        if (freezable == true)
        {
            this.makeFreezable(true);
        }
    }
     public  SurfacePlaneImpl(final Point location, final int zIndex, final Dimension dimension, final int globalAlpha, final boolean visibility, final int resourcePoolID, final byte resourceSchemaID, final int resourceID) {
        super( location, zIndex, dimension, globalAlpha, visibility);
        int id;
        try
        {
            id = natCreate(getName(), location.x, location.y, zIndex, dimension.width, dimension.height, globalAlpha, visibility);
        }
        catch(OutOfMemoryError e)
        {
            System.gc();
            id = natCreate(getName(), location.x, location.y, zIndex, dimension.width, dimension.height, globalAlpha, visibility);
        }
        setID(id);
        Canvas  planecanvas =  new Canvas(getName(),0, 0, dimension.width, dimension.height);   
        Canvas imageCanvas = new Canvas("DYNAMIC_MEMORY",resourcePoolID,resourceSchemaID,resourceID);  
        planecanvas.blit(imageCanvas,0, 0, imageCanvas.getAbsoluteWidth()-1, imageCanvas.getAbsoluteHeight()-1, 0, 0, dimension.width-1, dimension.height-1, 0, Canvas.BLITMODE_NO_TRANSPARENT);  

        planecanvas.dispose(); 
        planecanvas=null;
        imageCanvas.dispose();
        imageCanvas=null;
        if(visibility == true){ 
        show();
        }
    }
    public void dispose() {
        validateState();
        this.finalize();
    }
    public void freeze() {
        validateState();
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
        validateState();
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
        validateState();
        if (isPlaneFreezable != enable)
        {
            natMakeFreezable(this.getID(), enable);
            isPlaneFreezable = enable;
        }        
    }
    public boolean isFreezable() {
        validateState();
        return isPlaneFreezable;
    }
       
}
