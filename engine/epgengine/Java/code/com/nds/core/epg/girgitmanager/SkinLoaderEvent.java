package com.nds.core.epg.girgitmanager;

/**
 * SkinLoaderEvent is used to notify skin loader status via SkinLoaderStatusListener
 * 
 */
public class SkinLoaderEvent extends GirgitLoaderEvent {
		
	SkinLoader sLoader;
	
	SkinLoaderEvent(final SkinLoader sLoader, final int action, final int status) {
		super(action,status);
		this.sLoader = sLoader;		
	}
	
	/**
	 * Gets the skin loader from the loader event 
	 * 
	 * @return SkinLoader {@link com.nds.core.epg.girgitmanager.SkinLoader}
	 */
	public SkinLoader getLoader() {
		return sLoader;
	}
}
