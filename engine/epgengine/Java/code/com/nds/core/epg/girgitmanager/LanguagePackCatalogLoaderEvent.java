package com.nds.core.epg.girgitmanager;

/**
 * LanguagePackCatalogLoaderEvent is used to notify LanguagePack catalog loader status via 
 * LanguagePackCatalogLoaderStatusListener 
 */
public class LanguagePackCatalogLoaderEvent extends GirgitLoaderEvent {
	
	LanguagePackCatalogLoader lpLoader;
	LanguagePackCatalog	lpCatalog;
	
	LanguagePackCatalogLoaderEvent(final LanguagePackCatalogLoader lpLoader, final int action, final int status, final LanguagePackCatalog lpCatalog) {
		super(action,status);
		this.lpLoader  = lpLoader;
		this.lpCatalog = lpCatalog;
	}
	
	/**
	 * Gets the LanguagePack Catalog loader from the loader event 
	 * 
	 * @return LanguagePackCatalogLoader {link com.nds.core.epg.girgitmanager.LanguagePackCatalogLoader}
	 */
	public LanguagePackCatalogLoader getLoader() {
		return lpLoader;
	}
	
	/**
	 * Gets the theme catalog from loader event
	 * 
	 * @return ThemeCatalog {@link com.nds.core.epg.girgitmanager.ThemeCatalog}
	 */
	public LanguagePackCatalog getLanguagePackCatalog() {
		return lpCatalog;
	}
}
