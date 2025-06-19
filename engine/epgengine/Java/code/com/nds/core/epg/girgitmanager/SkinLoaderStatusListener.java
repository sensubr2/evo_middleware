package com.nds.core.epg.girgitmanager;

/**
 * Application will get notifications once the activity initiated on the skin loader is processed.
 */
public interface SkinLoaderStatusListener {
	/**
	 * Method to notify application about status of the activity initiated on skin loader .
	 * 
	 * @param event
	 * @see com.nds.core.epg.girgitmanager.SkinLoaderEvent
	 */
	public void notifySkinLoaderStatus(SkinLoaderEvent event);
	
}
