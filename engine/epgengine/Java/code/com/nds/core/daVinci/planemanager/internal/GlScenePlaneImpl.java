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
*  File Name       :GLScenePlane.java
*  Description     :class to create a GLScenePlane.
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

import java.awt.Dimension;
import java.awt.Point;

import com.nds.core.daVinci.planemanager.GlScenePlane;

public class GlScenePlaneImpl extends PlaneImpl implements GlScenePlane {

    private native  int natCreate(String name, int x, int y, int zIndex, int width , int height,int globalAlpha, boolean visibility);

    public  GlScenePlaneImpl(Point location, int zIndex, Dimension dimension) {
        super( location, zIndex, dimension, 255, true);
        int id;
        try
        {
            id = natCreate(getName(), location.x, location.y, zIndex, dimension.width, dimension.height, 255, true);
        }
        catch(OutOfMemoryError e)
        {
            System.gc();
            id = natCreate(getName(), location.x, location.y, zIndex, dimension.width, dimension.height, 255, true);
        }
        setID(id);       
    }

    public void dispose() {
        validateState();
        this.finalize();
    }
       
}

