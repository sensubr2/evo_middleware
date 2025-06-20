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
*  File Name       :GlScenePlane.java
*  Description     :interfaces specific to surface plane.
*  Module/Component: DV3
*  Author          : Barathiraja B
*  Date            : 13-02-2012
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
  * Defines the interfaces specific to GlScenePlane. 
  * GlScenePlane represents a logical plane, where 3D scenes can be associated with.
  * On visible state all associated scenes shall be displayed in the final output.
  */
public interface GlScenePlane extends Plane {

    /**
     * An existing plane is destroyed and the corresponding resources are released. The plane is made invisible.
     */
    public void dispose() ;
}
