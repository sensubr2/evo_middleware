//[FEATURE_GAMESENGINE_START]//


package com.nds.core.gamesengine;

import com.nds.core.gamesengine.background.TiledLayer;
import com.nds.core.gamesengine.sprite.Sprite;
/**
 * Controls the updation of individual sprites and tiled layers.
 * @author joelj
 *
 */
public class LayerManager {
	private int nativeReference;
	private static LayerManager layerManager;

	/**
	 * Constructor of the Layer Manager
	 */
	private LayerManager() {
		create();
	}

	/**
	 * Get the singleton object of the layermanager.
	 * @return the single instance of the layermanager.
	 */
	public static LayerManager getInstance(){
		if (layerManager == null) {
			layerManager = new LayerManager();
		}
		return layerManager;
	}

	/**
	 * Creates the layer manager
	 * @throws GamesEngineException if native call fails.
	 */
	private native void create() throws GamesEngineException;

	/**
	 * Add a tiled layer to the layer manager. If not added, it will not be displayed.
	 * The tiled layer will not be destroyed until all references to it have been removed, and it has been detached from the layer manager.
	 * @param tiledLayer The tiled layer to add to the layer manager.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void add(TiledLayer tiledLayer) throws GamesEngineException;

	/**
	 * Add a sprite to the layer manager. If not added, it will not be displayed.
	 * The sprite will not be destroyed until all references to it have been removed, and it has been detached from the layer manager.
	 * @param sprite Sprite to add to the layer manager.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void add(Sprite sprite) throws GamesEngineException;

	/**
	 * Checks if the tiled layer is contained within the layer manager.
	 * @param tiledLayer Tiled layer instance.
	 * @return true or false depending on whether tiled layer is contained in the manager.
	 * @throws GamesEngineException if native call fails.
	 */
	public native boolean contains(TiledLayer tiledLayer) throws GamesEngineException;

	/**
	 * Checks if the sprite is contained within the layer manager.
	 * @param sprite Sprite object to be checked.
	 * @return true or false depending on whether the sprite is contained in the manager.
	 * @throws GamesEngineException if native call fails.
	 */
	public native boolean contains(Sprite sprite) throws GamesEngineException;

	/**
	 * Remove sprite from the layer manager.
	 * @param sprite Sprite that is being removed.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void remove(Sprite sprite) throws GamesEngineException;

	/**
	 * Remove tiled layer from the layer manager.
	 * @param tiledLayer Tiled layer that is being removed.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void remove(TiledLayer tiledLayer) throws GamesEngineException;

	/**
	 * Removes all tiled layers from the layer manager.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void removeAllLayers()throws GamesEngineException;

	/**
	 * Removes all sprites from the layer manager.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void removeAllSprites()throws GamesEngineException;

	/**
	 * Removes all sprite/tiled layer objects from the layer manager.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void removeAll()throws GamesEngineException;

	/**
	 * Update the layer manager's visible objects.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void update() throws GamesEngineException;

	/**
	 * Invalidates area on the screen. The objects in the invalidated area will be drawn in the update cycle.
	 * @param x Starting x co-ordinate of the rectangle.
	 * @param y Starting y co-ordinate of the rectangle.
	 * @param width Width of the rectangle.
	 * @param height Height of the rectangle.
	 * @throws GamesEngineException if native call fails.
	 */
	public native void invalidate(int x, int y, int width, int height) throws GamesEngineException;

}

//[FEATURE_GAMESENGINE_END]//

