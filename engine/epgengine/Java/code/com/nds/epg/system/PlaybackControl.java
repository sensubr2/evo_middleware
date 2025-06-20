/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             						*
 *                                                                             									*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              						*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       					*
 * without whose prior written permission its contents must not be published,  					*
 * adapted or reproduced in any form or disclosed or issued to any third party.				*
 ********************************************************************************
 *                                                                             									*
 *  Project Name        :  VMEngine                                            							*
 *  Task/Module Name    :  com.nds.epg.system											*
 *  File Name           :  PlaybackControl.java    										*
 *  Author              :  Balaram N														*
 *  Originated          :									                  					*
 *                                                                             									*
 *  Description         :  Playback Control Configration 	          									*
 *                      :                                                      									*
 *                                                                             									*
 ********************************************************************************
 *                                                                             									*
 *  Last Modification  (Ref. PVCS for Modification History)                    						*
 ****************************************************************************** */
package com.nds.epg.system;


/**
 * <p>
 * Playback Control configuration Parameter.
 * </p>
 * <p>
 * PlayBack Control configuration contains the options which can be configured
 * for plyback. e.g. jumpDuration to Specific Location. Application can use this
 * setting to control the jump offset values during playback. Trick play banner
 * timeout setting can be used to control the duration of the trcikplay banner
 * on screen. The playbackControl can be comitted to storage by using
 * {@link com.nds.epg.system.SystemManager#setPlaybackControl()}
 */
public abstract interface PlaybackControl {
	/**
	 * Get the Play back Jump Duration in seconds. The default value is 30 secs.
	 * 
	 * @return Jump Duration.
	 */
	public abstract int getJumpDuration();

	/**
	 * Set the Play back Jump Duration in seconds. Persistent storage supports a
	 * maximum of 18 hours.
	 * 
	 * @param jumpDuration
	 *            which needs to be persisted.
	 * @throws IllegalArgumentException
	 *             If the jumpDuration is Negative or greater than maximum
	 *             limit..
	 */
	public abstract void setJumpDuration(int jumpDuration);

	/**
	 * Get the Trick play Banner Timeout in seconds. The default value is 3
	 * secs.
	 * 
	 * @return Trick play Banner Timeout
	 */
	public abstract int getTrickplayBannerTimeout();

	/**
	 * Set the Trick play Banner Timeout in seconds.
	 * 
	 * @param trickplayBannerTimeout
	 *            which needs to be persisted.
	 * @throws IllegalArgumentException
	 *             If the trickplayBannerTimeout is Negative or greater than
	 *             maximum limit(65535).
	 */
	public abstract void setTrickplayBannerTimeout(int trickplayBannerTimeout);

}
