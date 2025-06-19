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
*  Description     :defines the common interfaces supported by different davinci planes. 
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

package com.nds.core.daVinci.planemanager;

import java.awt.Point;

/**
 * The <code>Plane</code>  defines the common interfaces supported by different davinci planes. 
 * <b>Plane is a platform dependent feature and  supported only in CDI platforms for EPG's. (NOTE :ITV app shouldn't use planes for any purpose)</b>.
 */

public interface Plane {

    /**
     * Get the name associated with the plane. Required to create Canvas on the plane.
     */
    public String getName();

    /**
     * Get the global alpha of the plane
     */
    public  int getGlobalAlpha(); 

    /**
     * Get the zIndex of the plane
     */
    public  int getZIndex();

    /**
    * Get the position of the plane w.r.t top-left corner.
    */
    public Point getPosition();
    /**
     * Returns plane visibility status.
     * @return  <code>true</code> if the plane is currently invisible , otherwise <code>false</code>.
     */
    public boolean isHidden();
    
    /**
     * A hidden plane is made visible. That means, the plane shall be considered for OSD composition
     * If the plane is already visible, no action is taken
     */
    public void show();

     /**
     * A visible plane is made invisible. That means, the plane shall not be considered for OSD composition
     * If the plane is already invisible, no action shall be taken
     */
    public void hide();

    /**
     *The Global Alpha of the plane used for compositing the final OSD output shall be changed.
     * Global alpha of a plane shall not affect the contents of the plane. 
     * @param globalAlpha  The valid global alpha range is (0-255) else {@link  java.lang.IllegalArgumentException}
     * is thrown.
     */
    public void setGlobalAlpha(int globalAlpha);

     /**
      * The zIndex of the plane which specifies order of composition, shall be changed.
      * If the zIndex matches with the other existing planes, the latest plane will be overlaid on the older planes
      * with same zOrder. 
      * @param zIndex New zIndex, can be positive or negative and also two or more planes can have same zIndex.
      */
    public void setZIndex(int zIndex);

    /**
     * Move the plane to the front of other planes. The zIndex of the plane will be made equal to the zIndex of previous front plane.
     * @return new modified ZIndex of the plane.
     */
    public int bringToFront();

    /**
     * Move the plane to the back of other planes. The zIndex of the plane will be made equal to the zIndex of previous back  plane.
     * @return new modified ZIndex of the plane.
     */
    public int sendToBack();

    /**
      * The position of the plane w.r.t screen bounds shall be changed. 
      * The position of a canvas on a plane is always relative. That means, changing the position of the plane shall not affect the contents
      * of the canvases on the plane. 
      * @param position the new position should be such that, the plane should lie within screen bounds(input resolution) else  {@link  java.lang.IllegalArgumentException} is thrown 
      * and existing plane position remains unaffected.
      */
    public void setPosition(Point position);

}
