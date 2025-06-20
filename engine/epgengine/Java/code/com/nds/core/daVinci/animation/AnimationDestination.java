//[FEATURE_ANIMAGIK_V3_START]//
/* ******************************************************************************
 * Copyright © 2008: NDS Limited                                                *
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
 *  Task/Module Name    :  AnimationEngine										*
 *  File Name           :  AnimationSource.java      					        *
 *  Author              :  Uvarajap                                                     *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Class representing animation destination              	*
 *                      :  					                                	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:           $$Date:   Sep 20 2008 15:30:00  $ 	*
 *                                                                             	*
 ****************************************************************************** */

//TODO
package com.nds.core.daVinci.animation;

import com.nds.core.daVinci.planemanager.Plane;

/**
 * The <CODE>AnimationDestination</CODE> class represents the destination
 * for Animation.
 * 
 * Animation destination usually would be a Plane object.
 * 
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 * 
 */
public class AnimationDestination extends AbsAnimationDest {
	private Plane planeObj = null;

	private AnimationDestination() {
		// Forcefully avoiding the use of default constructor.
	}

	/**
	 * Constructs an animation destination.
	 * 
	 * @param srcPlaneObj
	 *            The Plane instance to be used as destination for animation.
	 */
	public AnimationDestination(Plane srcPlaneObj) {
		planeObj = srcPlaneObj;
	}

}
//[FEATURE_ANIMAGIK_V3_END]//

