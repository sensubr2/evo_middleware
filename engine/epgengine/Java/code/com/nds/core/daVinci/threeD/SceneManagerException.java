//[FEATURE_3D_UI_ENGINE_START]//
/* ******************************************************************************
 * Copyright ? 2008: NDS Limited                                                *
 *                                                                              *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                              *
 *                                                                              *
 * The copyright of this code and related documentation together with any other *
 * associated intellectual property rights are vested in NDS Limited and may not*
 * be used except in accordance with the terms of the licence that you have     *
 * entered into with NDS Limited. Use of this material without an express       *
 * licence from NDS Limited shall be an infringement of copyright and any other *
 * intellectual property rights that may be incorporated with this material.    *
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                             *
 *  Task/Module Name    :  Scene										*
 *  File Name           : SceneManagerException.java  			                *
 *  Author              :  SindhuraP                                         *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  SceneManagerException class for exception            	*
 *                          :  handling.                                        	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:     $$Author:           $$Date:     $ 	                        *
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.daVinci.threeD;


/*
 * SceneManagerException is raised if application attempts to perform an 
 * operation on an scenemanager object in an invalid state
 */
public class SceneManagerException extends Exception {


    /**
	 * Constructs an SceneException object
	 */
    public SceneManagerException() {
		super();
	}
    
 
}

//[FEATURE_3D_UI_ENGINE_END]//
