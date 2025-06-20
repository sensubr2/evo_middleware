package com.nds.core.epg.girgitmanager;

/**
 * ThemeCatalogLoaderEvent is used to notify theme catalog loader status via 
 * ThemeCatalogLoaderStatusListener 
 */
public class ThemeCatalogLoaderEvent extends GirgitLoaderEvent {
	
	ThemeCatalogLoader tLoader;
	ThemeCatalog	tCatalog;
	
	ThemeCatalogLoaderEvent(final ThemeCatalogLoader tLoader, final int action, final int status, final ThemeCatalog tCatalog) {
		super(action,status);
		this.tLoader  = tLoader;
		this.tCatalog = tCatalog;
	}
	
	/**
	 * Gets the Theme Catalog loader from the loader event 
	 * 
	 * @return ThemeCatalogLoader {link com.nds.core.epg.girgitmanager.ThemeCatalogLoader}
	 */
	public ThemeCatalogLoader getLoader() {
		return tLoader;
	}
	
	/**
	 * Gets the theme catalog from loader event
	 * 
	 * @return ThemeCatalog {@link com.nds.core.epg.girgitmanager.ThemeCatalog}
	 */
	public ThemeCatalog getThemeCatalog() {
		return tCatalog;
	}
}
