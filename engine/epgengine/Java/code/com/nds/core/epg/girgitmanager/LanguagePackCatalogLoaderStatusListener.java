package com.nds.core.epg.girgitmanager;

/**
 * Application will get notifications once the activity initiated on the LanguagePack catalog loader is processed.
 */
public interface LanguagePackCatalogLoaderStatusListener {
	/**
	 * Method to notify application about status of the activity initiated on LanguagePack catalog loader .
	 * 
	 * @param event
	 * @see com.nds.core.epg.girgitmanager.LanguagePackCatalogLoaderEvent
	 */
	public void notifyLanguagePackCatalogLoaderStatus(LanguagePackCatalogLoaderEvent event);
}
