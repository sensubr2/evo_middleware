package com.nds.core.epg.girgitmanager;

/**
 * Application will get notifications once the activity initiated on the HouseKeeping loader is processed.
 */
public interface HouseKeepingLoaderStatusListener {
	/**
	 * Method to notify application about status of the activity initiated on HouseKeeping loader .
	 * 
	 * @param event
	 * @see com.nds.core.epg.girgitmanager.HouseKeepingLoaderEvent
	 */
	public void notifyHouseKeepingLoaderStatus(HouseKeepingLoaderEvent event);
	
}
