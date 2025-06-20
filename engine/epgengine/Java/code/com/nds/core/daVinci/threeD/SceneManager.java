//[FEATURE_3D_UI_ENGINE_START]//
package com.nds.core.daVinci.threeD;
import com.nds.core.daVinci.Canvas;


/** 
 * SceneManager class provides 3D scene management functionalities like  loading a scene, unloading a scene, locking a scene etc. 
 * A SceneManager is associated to a GLScenePlane, which serves as a display window for all its scenes. 
 */
public interface SceneManager 
{		
  /**
     * This API is used to load the COLLADA binary asset which contains the complete set of 
     * information regarding the scene. While loading the scene, the static data associated to the scene like textures,
     * animations, camera etc will be loaded and will be ready for display.
     *
     * @param   resName 	The name of the scene file(full path) to be loaded.
     * @return   Scene 		The scene object which has been loaded.
     * @throws SceneException On load error.
     */
	public Scene loadScene(String resPath,String resName) throws SceneException;
	
  /**
	* This API is used to unload and free the resources whatever static been associated with it. 
     * 
     * @param   scene 	 The scene which needs to be freed.
     * @throws SceneException On illegal scene instance.
     */	
	public void unloadScene(Scene scene) throws SceneException;
	
	/**
     * This API is used to dynamically update the materials associated to a geometry. A scene is a collection of geometry and each geometry 
     * will be associated with a material which contains reference to the texture. Some of the geometry have the static texture and 
     * some have dynamic texture which needs to be updated by the Application at different stages.  A DavinciCanvas can be created and can 
     * be used as a texture to a geometry. 
     * A rendering lock will be acquired during this call, which will prevent the scene from getting rendered while the dynamic data is being updated.
     * <B>This call is mainly used when a texture is shared across all scenes ( usecase - Texture Atlas). If the common data is updated, the updated contents
     * will be reflected in all the scenes.</B>
     *
     * @param matName - Name of the material for which the texture has to be updated.
     * @param canvas  -  Represents the dynamic content which needs to be mapped as a texture.
     * @throws SceneManagerException - On invalid input. 
     */
	public void setAppTexture(String matName, Canvas canvas) throws SceneManagerException;
	
}
//[FEATURE_3D_UI_ENGINE_END]//
