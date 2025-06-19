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
*  File Name       :PlaneFactory.java
*  Description     :Defines factory methods to create planes . 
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

import java.awt.Color;
import java.awt.Dimension;
import java.awt.Point;

import com.nds.core.daVinci.planemanager.internal.ColorPlaneImpl;
import com.nds.core.daVinci.planemanager.internal.GlScenePlaneImpl;
import com.nds.core.daVinci.planemanager.internal.SurfacePlaneImpl;

/**
 * <p>
 * <code>PlaneFactory</code> defines the factory methods to create plane objects. This class  can not be
 * instantiated.
 * </p>
 * <b>Plane is a platform dependent feature and  supported only in CDI platforms for EPG's. (NOTE :ITV app shouldn't use planes for any purpose)</b>.
 */
public class PlaneFactory {

    private PlaneFactory(){
    }

    /**
     * Creates a SurfacePlane object.After successful creation of a plane, canvases may be created by the Application 
     * on the plane and thus, all canvas operations may be performed. To create canvas use the {@link com.nds.core.daVinci.Canvas} constructors
     * by passing plane name as type. The created plane, when visible, is composed in 
     * the final output at the specified z-index. {@link java.lang.OutOfMemoryError} is thrown if sufficient memory is not available at the instance.
     *
     * @param location            specifies plane start position.
     * @param zIndex              can be positive or negative and also two or more planes can have same zIndex. If the zIndex matches with the other existing planes, the  
     *                                   plane will be overlaid on the older planes with same zOrder.
     * @param dimension         width and height of plane. The location and dimension should be such that the plane lies within screen bounds(input resolution) else
     *                                  {@link  java.lang.IllegalArgumentException} is thrown.
     * @parma globalAlpha       should be in rangle (0 - 255) with value 0 being transparent and 255 being opaque.Any value outside range results in {@link  java.lang.IllegalArgumentException}.
     *                                  Global alpha of a plane shall not affect the contents of the plane. That means, reading from or writing to a canvas shall be done on the actual contents of the plane, 
     *                                  without considering the global alpha.
     * @param visibility           <code>true -</code> plane will be considered for composition as soon as its created. <code>false -</code> plane will be in hidden state.
     *
     */
    public static SurfacePlane createSurfacePlane(Point location, int zIndex, Dimension dimension, int globalAlpha, boolean visibility, boolean freezable) {
        return new SurfacePlaneImpl(location, zIndex, dimension, globalAlpha, visibility, freezable);
    }

    /**
     * A new color-plane is created. Color-planes are logical, with a color value associated with it. Hence, there is no 
     * frame buffer memory associated with a color-plane. Canvas cannot be created on color-planes.The created plane, 
     * when visible, is composed in the final output at the specified z-index.
     * @param location            specifies plane start position.
     * @param zIndex             can be positive or negative and also two or more planes can have same zIndex. If the zIndex matches with the other existing planes, the  
     *                                  plane will be overlaid on the older planes with same zOrder.
     * @param dimension         width and height of plane. The location and dimension should be such that the plane lies within screen bounds(input resolution) else
     *                                  {@link  java.lang.IllegalArgumentException} is thrown.
     * @parma globalAlpha       should be in rangle (0 - 255) with value 0 being transparent and 255 being opaque.Any value outside range results in {@link  java.lang.IllegalArgumentException}.
     * @param visibility           <code>true -</code> plane will be considered for composition as soon as its created. <code>false -</code> plane will be in hidden state and not considered for
     *                                  composition.
     * @param color               color of the plane. the final alpha value will be combination of alpha component of color and global alpha.
     */
    public static ColorPlane createColorPlane(Point location, int zIndex, Dimension dimension, int globalAlpha, Color color, boolean visibility, boolean freezable) {
        return new ColorPlaneImpl(location, zIndex, dimension, globalAlpha, color, visibility, freezable);
    }

    /**
     * A new color-plane is created with flexible composition mode.A color-plane is a logical plane, with a color value associated with it.  
     * There is no frame buffer memory associated with a color-plane. Canvas cannot be created on color-plane. 
     * This method with FILL mode composition can be used to erase the underlying planes when set with a transparent color, 
     * to make the contents of the video-surface, especially PIP video, visible.
     * @param location           specifies plane start position.
     * @param zIndex             can be positive or negative and also two or more planes can have same zIndex. If the zIndex matches with the other existing planes, the  
     *                           plane will be overlaid on the older planes with same zOrder.
     * @param dimension          width and height of plane. The location and dimension should be such that the plane lies within screen bounds(input resolution) else
     *                           {@link  java.lang.IllegalArgumentException} is thrown.
     * @parma globalAlpha        should be in rangle (0 - 255) with value 0 being transparent and 255 being opaque.Any value outside range results in {@link  java.lang.IllegalArgumentException}.
     * @param color              color of the plane.The final alpha value will be combination of alpha component of color and global alpha.
     * @param visibility         <code>true -</code> plane will be considered for composition as soon as its created. <code>false -</code> plane will be in hidden state and not considered for
     *                           composition.
     * @param freezable          <code>true-</code> Plane will be made freezable.
     * @param compositionMode    This mode can be either set to blend or copy. In case of fill mode with transparent color, 
     *                           whole plane will act as a see through window. Default mode is {@link  com.nds.core.daVinci.planemanager.ColorPlane#COMPOSITION_MODE_SHADE}.
     *      
     */
      public static ColorPlane createColorPlane(Point location, int zIndex, Dimension dimension, int globalAlpha, Color color, boolean visibility, boolean freezable, int compositionMode) {
        return new ColorPlaneImpl(location, zIndex, dimension, globalAlpha, color, visibility, freezable, compositionMode);
    }
    /**
     * Creates a SurfacePlane object. It creates a surface plane for the given dimension, decodes the image data to the surface plane and if required, it resizes the image to the plane dimension. After successful creation of a plane, canvases may be created by the	  
     * Application  on the plane and thus, all canvas operations may be performed. The created plane, when visible, is composed in 
     * the final output at the specified z-index.
     * @param location            specifies plane start position.
     * @param zIndex              can be positive or negative and also two or more planes can have same zIndex. If the zIndex matches with the other existing planes, the  
     *                                   plane will be overlaid on the older planes with same zOrder.
     * @param dimension         width and height of plane. The location and dimension should be such that the plane lies within screen bounds(input resolution) else
     *                                  {@link  java.lang.IllegalArgumentException} is thrown.
     * @parma globalAlpha       should be in rangle (0 - 255) with value 0 being transparent and 255 being opaque.Any value outside range results in {@link  java.lang.IllegalArgumentException}.
     *                                  Global alpha of a plane shall not affect the contents of the plane. That means, reading from or writing to a canvas shall be done on the actual contents of the plane, 
     *                                  without considering the global alpha.
     * @param visibility           <code>true -</code> plane will be considered for composition as soon as its created. <code>false -</code> plane will be in hidden state.
     * @param resourcePoolID    identifier of resource pool. Pass the constant <code>ResourcePoolConstants.RESOURCE_POOL_ID_GIRGIT_1_0</code> when using older GIRGIT_1_0 resource pool.
     * @param resourceSchemaID  resource type identifier. Valid types are GIRGIT_IMAGE and CUSTOM image resource.
     * @param resourceID        identifier of the resource in resourcepool.
     */

    public static SurfacePlane createSurfacePlane(Point location, int zIndex, Dimension dimension, int globalAlpha, boolean visibility, int resourcePoolID, byte resourceSchemaID, int ResourceID){
        return new SurfacePlaneImpl(location, zIndex, dimension, globalAlpha, visibility,resourcePoolID,resourceSchemaID,ResourceID);
    }

    /**Creates a GlScenePlane object. After successful creation of a plane, 3D scene manager may be associated with the plane 
     *to render the 3D scenes, whcih will be displayed in the final output at the specified z-index. 
     * @param location            specifies plane start position.
     * @param zIndex             can be positive or negative and also two or more planes can have same zIndex. If the zIndex matches with the other existing planes, the  
     *                                  plane will be overlaid on the older planes with same zOrder.
     * @param dimension         width and height of plane. The location and dimension should be such that the plane lies within screen bounds(input resolution) else
     *                                  {@link  java.lang.IllegalArgumentException} is thrown.
     */
    public static GlScenePlane createGlScenePlane (Point location, int zIndex, Dimension dimension){
        return new GlScenePlaneImpl(location, zIndex, dimension);
    }
}

