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
*  Description     :defines interfaces specific to ColorPlane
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
package com.nds.core.daVinci.planemanager;

import  java.awt.Color;


/** 
 * Defines the interfaces specific to Colorplane.  ColorPlane represent a plane, that doesn't have a physical memory. 
 * However, the entire plane is filled with the specified color. The color can be visible or invisible, 
 * depending on the alpha value in the color. Further the globalAlpha value is applied on the plane to further control
 * the transparency of the plane.
 * <b>On plane creation, if Composition mode is FILL with transparent color, whole plane will act as a seethrough window</b>
 * <b> Plane is a platform dependent feature and  supported only in CDI platforms for EPG's. (NOTE :ITV app shouldn't use planes for any purpose)</b>.
 */

public interface ColorPlane extends Plane, Freezable {
    /**
      * This mode shall be used to set colorplane composition to blend mode, 
      * where-in for semitransparant color, color plane will be merged with the underlying planes.
      */
    public static final int COMPOSITION_MODE_SHADE = 0;

    /**
      * This mode shall be used to set color plane composition to fill mode,
      * where the plane will not be merged(will look opaque) with the underlying planes.  
      * In case of fully transparent color, this mode creates a hole punching the underlying planes.
      */
    public static final int COMPOSITION_MODE_FILL = 1;
      /**
      * Get the color of the plane 
      */
    public Color getColor() ;

    /**
      * Change the color of the plane.If the plane is visible, the change in the color of the plane will be reflected
      * immediately in the output.
      */
    public void setColor(Color color) ;
}
