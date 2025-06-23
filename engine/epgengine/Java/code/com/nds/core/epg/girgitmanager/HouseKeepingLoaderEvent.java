package com.nds.core.epg.girgitmanager;

/**
 * HouseKeepingLoaderEvent is used to notify housekeeping loader status via 
 * HouseKeepingLoaderStatusListener 
 */
public class HouseKeepingLoaderEvent extends GirgitLoaderEvent {
		
	HouseKeepingLoader hLoader;
	
	HouseKeepingLoaderEvent(final HouseKeepingLoader hLoader, final int status) {
		super(GirgitLoaderEvent.ACTION_LOAD,status);
		this.hLoader = hLoader;		
	}
	
	/**
	 * Gets the HouseKeeping Loader from the loader event 
	 * 
	 * @return HouseKeepingLoader {link com.nds.core.epg.girgitmanager.HouseKeepingLoader}
	 */
	public HouseKeepingLoader getLoader() {
		return hLoader;
	}
	
	/**
	 * Gets the HouseKeeping activity from the loader event 
	 * 
	 * @return HouseKeepingActivity {link com.nds.core.epg.girgitmanager.HouseKeepingActivity}
	 */
	public HouseKeepingActivity getHouseKeepingActivity() {
		return hLoader.getHouseKeepingActivity();
	}
}

