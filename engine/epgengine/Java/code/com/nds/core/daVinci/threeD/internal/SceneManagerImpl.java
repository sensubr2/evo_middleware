//[FEATURE_3D_UI_ENGINE_START]//
package com.nds.core.daVinci.threeD.internal;
import com.nds.core.daVinci.Canvas;
import com.nds.core.daVinci.planemanager.GlScenePlane;
import com.nds.core.daVinci.threeD.Scene;
import com.nds.core.daVinci.threeD.SceneException;
import com.nds.core.daVinci.threeD.SceneManager;
import com.nds.core.daVinci.threeD.SceneManagerException;

public class SceneManagerImpl implements SceneManager 
{

	private int scnMgrHandle ;
	
	private native void natLockRendering(int scnMgrHandle, boolean lock_flag);
	private native void natsetAppTexture(int scnMgrHandle, String assetName, Canvas canvas);
	private native void natGetSceneManagerInstance(GlScenePlane pln_hdl);
	private native void natLoadScene(Scene sceneObj, int scnMgrHandle,String resPath,String resName);
	private native void natUnloadScene(Scene obj);
	private native void natDestroySceneManagerInstance(int scnMgrHdle);
	
	public SceneManagerImpl(GlScenePlane plane)
	{
		natGetSceneManagerInstance(plane);
	}
	public Scene loadScene(String resPath,String resName) throws SceneException
	{
		final Scene sceneObj = new SceneImpl();
		natLoadScene(sceneObj,scnMgrHandle,resPath,resName);
		return sceneObj;
	}
	
	
	public void unloadScene(Scene sceneObj) //throws SceneException
	{
		 natUnloadScene(sceneObj);
	}
	
	public void lockRendering(boolean lock_flag)
	{
		 natLockRendering(scnMgrHandle, lock_flag);
	}
	

	public void setAppTexture(String matName, Canvas canvas) throws SceneManagerException
	{
		 natsetAppTexture(scnMgrHandle, matName, canvas);
	}

	public void destroy()
	{
		natDestroySceneManagerInstance(scnMgrHandle);
	}
	
}
//[FEATURE_3D_UI_ENGINE_END]//
