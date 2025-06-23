//[FEATURE_3D_UI_ENGINE_START]//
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
 *  Project Name        :  Davinci                                             *
 *  Task/Module Name    :  AnimationEngine										*
 *  File Name           :  Animation.java      					                *
 *  Author              :                                                       *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Animation class for configuring and controlling     	*
 *                      :  animation instances.                                	*
 *                                                                             	*
 ******************************************************************************* */

package com.nds.core.daVinci.animation;

import com.nds.core.daVinci.threeD.*;



/**
 * The class represents a 3D scene animation configuration.
 * The animation behavior will be based on the configuration parameters. The
 * application can use the ThreeDSceneAnimationCfg class's specific variants for
 * setting up an animation.
 * <P>
 * The following basic steps needs to be followed for starting an 3D scene animation -
 * <UL>
 * <LI>Load a 3D scene via SceneManager </LI>
 * <LI>Create an ThreeDSceneAnimationCfg object with scene and the timeline to be played</LI>

 * <LI>Create an ThreeDAnimation object and associate the configuration object</LI>
 * <LI>Create an Animator object with Animation</LI>
 * <LI>Start the animator by calling the start() method from the animator</LI>
 * </UL>
 * </P>
 
 * 
 * <BR>
 * <B>Note:</B> Usage of this Class shall be restricted only for platforms where
 * the support is being agreed upon. So get in touch with project team for the
 * availability of this feature<BR>
 * 
 * 
 */
public class ThreeDSceneAnimationCfg extends AbsThreeDAnimationCfg {

	ThreeDAnimationSrc aniSrcMapList[];
	Scene sceneObj;
	int startMarker;
	int endMarker;
	int loopPlayMode;
	int loopCount;

	


	
	/**
	 * Constructor for configuring the 3D scene animation properties.
	 * 
	 * @param sceneObj
	 *            The scene which is to be played.
	 * @param startMarker
	 *            Start Marker of the scene time line.
	 * @param endMarker
	 *            End Marker of the scene time line.
	 * @param loopPlayMode
	 *            Type of loop play.
	 * @param loopCount
	 *            No of times animation have to repeat, if loop mode set.
	 * 
	 * @throws AnimationCfgException
	 * 			Throws exception on invalid configuration	
	 * 
	 * <P>
	 * Note: The GLScenePlane associated with the given Scene shall be considered as Animation destination.
	 * </P>
	 * 
	 * @see com.nds.core.daVinci.ThreeD.SceneManager
	 * @see com.nds.core.daVinci.ThreeD.Scene
	 */
	public ThreeDSceneAnimationCfg(Scene sceneObj,
								int startMarker,
								int endMarker,
								int loopPlayMode,
								int loopCount)
			throws AnimationCfgException {
		
	// [PU COMMENT] TODO: Need to validate
		this.sceneObj = sceneObj;
		this.startMarker = startMarker;
		this.endMarker = endMarker;
		this.loopPlayMode = loopPlayMode;
		this.loopCount = loopCount;	
	}	

	/**
	 * Constructor for configuring the 3D scene animation properties.
	 * 
	 * @param sceneObj
	 *            The scene which is to be played.
	 * @param aniSrcMapList
	 * 			The list textures which needs to be overridden on scene animation dynamically.           
	 * @param startMarker
	 *            Start Marker of the scene time line.
	 * @param endMarker
	 *            End Marker of the scene time line.
	 * @param loopPlayMode
	 *            Type of loop play.
	 * @param loopCount
	 *            No of times animation have to repeat, if loop mode set.
	 * 
	 * @throws AnimationCfgException
	 * 			Exception will be thrown on invalid cfg params.	
	 * 
	 * <P>
	 * Note: The GLScenePlane associated with the given Scene shall be considered as Animation destination.
	 * </P>
	 * 
	 * @see com.nds.core.daVinci.ThreeD.SceneManager
	 * @see com.nds.core.daVinci.ThreeD.Scene
	 */
	public ThreeDSceneAnimationCfg(Scene sceneObj,
								ThreeDAnimationSrc aniSrcMapList[],
								int startMarker,
								int endMarker,
								int loopPlayMode,
								int loopCount)
			throws AnimationCfgException {
		
		this.sceneObj = sceneObj;
		this.startMarker = startMarker;
		this.endMarker = endMarker;
		this.loopPlayMode = loopPlayMode;
		this.loopCount = loopCount;	
		this.aniSrcMapList = aniSrcMapList;
		}
	}

//[FEATURE_3D_UI_ENGINE_END]//
