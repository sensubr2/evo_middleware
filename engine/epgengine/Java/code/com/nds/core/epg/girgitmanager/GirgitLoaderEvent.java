package com.nds.core.epg.girgitmanager;

/**
 * Girgit Loader event
 *
 */
public class GirgitLoaderEvent {
	/**
	 * Action type Load
	 */
	public static final int ACTION_LOAD 	= 0;

	/**
	 * Action type UnLoad
	 */
	public static final int ACTION_UNLOAD 	= 1;


	private int action;

	private int status;

	GirgitLoaderEvent(final int action, final int status) {
		this.action 	= action;
		this.status 	= status;
	}

	/**
	 * Gets the action initiated on the loader
	 * @return action
	 */
	public int getAction() {
		return this.action;
	}

	/**
	 * Gets the status of loader action
	 *
	 * @return status
	 * @see com.nds.core.epg.girgitmanager.UpdateManager
	 */
	public int getStatus() {
		return this.status;
	}
}

