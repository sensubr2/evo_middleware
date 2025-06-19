package com.nds.core.epg.girgitmanager;

/**
 * Application will get notifications once the activity initiated on the theme catalog loader is processed.
 */
public interface ThemeCatalogLoaderStatusListener {
	/**
	 * Method to notify application about status of the activity initiated on theme catalog loader .
	 * 
	 * @param event
	 * @see com.nds.core.epg.girgitmanager.ThemeCatalogLoaderEvent
	 */
	public void notifyThemeCatalogLoaderStatus(ThemeCatalogLoaderEvent event);
}
