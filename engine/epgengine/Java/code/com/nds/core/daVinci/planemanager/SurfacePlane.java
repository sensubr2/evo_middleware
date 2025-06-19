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
*  Description     :interfaces specific to surface plane.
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


/**
  * Defines the interfaces specific to SurfacePlane. SurfacePlane represents a physical plane with memory and canvases
  * can be created on SurfacePlane.
  * <b>Plane is a platform dependent feature and  supported only in CDI platforms for EPG's. (NOTE :ITV app shouldn't use planes for any purpose).</b>
  */
public interface SurfacePlane extends Plane,Freezable {

    /**
     * An existing plane is destroyed and the corresponding memory is released. The plane is made invisible.
     * All the canvases created on the plane are no longer valid and hence must be disposed <b>before</b> destroying a plane.
     * Any operation on already disposed SurfacePlane will result in {@link  java.lang.IllegalStateException} 
     */
    public void dispose() ;
}
