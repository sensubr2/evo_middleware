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
*  File Name       :Plane.java
*  Description     :Abstract base class for davinci plane support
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

import java.awt.Dimension;
import java.awt.Point;

import com.nds.core.daVinci.planemanager.Plane;

/**
 * The <code>PlaneImpl</code> is an abstract class and has common generic implementation of Plane interface. 
 *However, this class is incomplete, and hence, cannot be instantiated .
 */
public abstract class PlaneImpl implements Plane{

    private String name;     
    private Point location;
    private Dimension dimension;
    private  int id;
    private int zIndex;
    private int globalAlpha;
    private boolean visibility;
    protected boolean disposed;
    private static int planeNameCounter = 0;

    private native void natSetVisibility(int id, boolean visibility);
    private native void natSetGlobalAlpha(int globalAlpha, int id);
    private native void natSetZIndex(int zIndex, int id);
    private native void natSetPosition(int x, int y, int id);
    private native int natBringToFront(int id);
    private native int natSendToBack(int id);
    private native void natFinalize(int planeID);
   
   protected PlaneImpl(Point location, int zIndex, Dimension dimension, int globalAlpha, boolean visibility) {
        if (globalAlpha < 0  || globalAlpha > 255 || location == null || dimension == null ||location.x < 0 || location.y < 0) 
        {
            throw new IllegalArgumentException(" Invalid Plane creation parameters");
        }
        this.location = location;
        this.zIndex = zIndex;
        this.dimension = dimension;
        this.visibility = visibility;
        this.globalAlpha = globalAlpha;
        this.name = generatePlaneName();
    }

    public int getID() {
        validateState();
        return this.id;
    }

    public String getName() {
       validateState();
       return name;
    }
    public  int getGlobalAlpha() {
        validateState();
        return globalAlpha;      
    }
    
    public  int getZIndex() {
        validateState();
        return zIndex;
    }

	public Point getPosition() {
		validateState();
		return location;
		}
    public boolean isHidden() {
        validateState();
        return (visibility ? false:true);
    }
    public void show() {
        validateState();
        if (visibility == false)
        {
            natSetVisibility(this.id, true);
            visibility = true;
        }
    
    }

    public void hide() {
        validateState();
        if (visibility == true)
        {
            natSetVisibility(this.id, false);
            visibility = false;
        }
    
    }
   
    public void setGlobalAlpha(int globalAlpha) {
        validateState();
        if (globalAlpha < 0  || globalAlpha > 255) 
        {
            throw new IllegalArgumentException(" Global alpha should be in range 0-255");
        }
        if (this.globalAlpha != globalAlpha)
        {
            natSetGlobalAlpha(globalAlpha, this.id);
            this.globalAlpha = globalAlpha;
        }
    }
    
    public void setZIndex(int zIndex) {
        validateState();
        if (this.zIndex != zIndex)
        {
            natSetZIndex(zIndex, this.id);
            this.zIndex = zIndex;
        }       
    }

    public int bringToFront() {
        validateState();
	  zIndex = natBringToFront(this.id);
        return zIndex;
    }

    public int sendToBack() {
        validateState();
        zIndex = natSendToBack(this.id);
        return zIndex;
    }
    
    protected void validateState() {
        if (this.disposed == true)
        {
            throw new IllegalStateException("Plane is disposed and no more operations are permitted");
        }
        
    }

    protected void setID(int id) {
        if (this.id != 0)
        {
            throw new IllegalStateException(" PlaneID can be set only once");
        }
        this.id = id;
    }

    public void setPosition(Point position) {
         validateState();
         natSetPosition(position.x, position.y, this.id);
         
    }

    
    /**
     * The class finalizer. Called in standard JNI during garabge collection.
     */
    protected  void finalize() {
            if (this.disposed == false) /* Destroy native plane object if application has not destroyed it explicitely */
            {
                natFinalize(this.id);
                this.disposed = true;
            }
    }
    protected  String generatePlaneName() {
            ++planeNameCounter;
            final StringBuffer strbuf = new StringBuffer("PLANE_");   /* String buffer used keeping performance in mind */
            strbuf.append(planeNameCounter);
            strbuf.append('_');
            strbuf.append(dimension.width);
            strbuf.append('X');
            strbuf.append(dimension.height);
            if (planeNameCounter == Integer.MAX_VALUE)
            {
                planeNameCounter = 1;
            }
            return strbuf.toString();
    }

}
