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
 *  Task/Module Name    :  com.nds.epg.stream											*
 *  File Name           :  PlaybackConfig.java    										*
 *  Author              :  Ruchi D														*
 *  Originated          :									                  					*
 *                                                                             									*
 *  Description         :  Playback Configration 	          									*
 *                      :                                                      									*
 *                                                                             									*
 ********************************************************************************
 *                                                                             									*
 *  Last Modification  (Ref. PVCS for Modification History)                    						*
 ****************************************************************************** */

package com.nds.epg.stream;

import com.nds.core.epg.stream.PlaybackConfigImpl;
import com.nds.epg.appbase.InvalidParameterException;

/**
 * <p>
 * Playback configuration Parameter.
 * </p>
 * <p>
 * PlayBack configuration contains the parameters which can be configured e.g.
 * Speed/position/offset/preview mode.Application can set all the parameters for
 * playback according to their requirement. The values set are only valid for
 * one Playback session
 * 
 */
public abstract class PlaybackConfig {

	/**
	 * The play back start offset position used to start from beginning
	 */
	public static final int PLAYBACK_OFFSET_START = 0;

	/**
	 * The play back start offset position used to start from end
	 */
	public static final int PLAYBACK_OFFSET_END = 1;

	/**
	 * The play back start offset position used to start from the current
	 * position
	 */
	public static final int PLAYBACK_OFFSET_CURRENT = 2;

	/**
	 * LED Mode OFF
	 */
	public static final int LED_MODE_OFF = 0;

	/**
	 * LED Mode Normal
	 */
	public static final int LED_MODE_ON = 1;

	/**
	 * Special mode for demonstrating LED's operations)
	 */
	public static final int LED_MODE_DEMO = 2;
	
	private static PlaybackConfig instance = null;

	/**
	 * Get the instance of PlaybackConfigParam .
	 * 
	 * @return PlaybackConfig object
	 */

	public static PlaybackConfig getPlaybackConfig() {

		if (instance == null) {
			instance = new PlaybackConfigImpl();
		}
		return instance;
	}

	/**
	 * Get the Play back speed.
	 * 
	 * @return speed - the speed of the current play back.
	 */
	public abstract int getSpeed();

	/**
	 * Set the Play back speed. Valid Speed is bound by a driver restriction,
	 * which says, -120K <= speed <= 120K , i.e a valid speed should be within
	 * -120K to 120K and should be a multiple of 100
	 * 
	 * @param speed
	 *            speed should range between -120K to 120K and should be
	 *            multiple of 100
	 */
	public abstract void setSpeed(int speed);

	/**
	 * Get the Play back offset.
	 * 
	 * @return offset constants which is exposed in PlaybackConfig class
	 */
	public abstract int getOffset();

	/**
	 * Set the Play back offset.
	 * 
	 * @param offset
	 *            constants which is exposed in PlaybackConfig class
	 * @throws InvalidParameterException
	 */
	public abstract void setOffset(int offset) throws InvalidParameterException ;

	/**
	 * Get the Play back position relative to the offset set.
	 * 
	 * @return position The position should be in milliseconds
	 */
	public abstract int getPosition();

	/**
	 * Set the Play back position relative to the offset set.
	 * 
	 * @param position
	 *            The position should be in milliseconds
	 */
	public abstract void setPosition(int position);

	/**
	 * Get the Play back Preview Mode. If the preview mode is set TRUE then, the
	 * play back will not affect any persistent data stored by the XPVR
	 * 
	 * @return previewMode
	 */
	public abstract boolean getPreviewMode();

	/**
	 * Set the Play back Preview Mode. If the preview mode is set TRUE then, the
	 * play back will not affect any persistent data stored by the XPVR
	 * 
	 * @param previewMode
	 *            TRUE/FALSE
	 */

	public abstract void setPreviewMode(boolean previewMode);

	/**
	 * Get the LED Display Mode for the play back.
	 * 
	 * @return LED mode LED mode, either {@link PlaybackConfig#LED_MODE_OFF}
	 *         , {@link PlaybackConfig#LED_MODE_NORMAL} or
	 *         {@link PlaybackConfig#LED_MODE_DEMO}
	 */
	public abstract int getLEDMode();

	/**
	 * Set the LED Display Mode for the play back.
	 * 
	 * @param ledMod
	 *            LED mode, either {@link PlaybackConfig#LED_MODE_OFF},
	 *            {@link PlaybackConfig#LED_MODE_NORMAL} or
	 *            {@link PlaybackConfig#LED_MODE_DEMO}
	 * 
	 * @throws IllegalArgumentException
	 *             - If the LED mode is invalid
	 */
	public abstract void setLEDMode(int ledMod);
	
	/**
	 * Set the offerId associated with the requested play back content.
	 * OfferId is required to fetch delivery URI for <strong>ABR VOD</strong> play back.  
	 * 
	 * @param offerId
	 */
	public abstract void setOfferId(long offerId);

	/**
	 * Get the offerId associated with the currently playing content.
	 * 
	 * @return - offerId
	 */
	public abstract long getOfferId();

	/**
	 * Set the FECM associated with the requested play back content. 
	 * In case of DRM protected ABR VOD content,FECM is required to set from application. 
	 * 
	 * @param - fecm
	 */
	public abstract void setFECM(byte[] fecm);

	/**
	 * Get the FECM associated with the currently playing content.
	 * 
	 * @return - FECM associated with the currently playing content.
	 */
	public abstract byte[] getFECM();

	/**
	 * Method to set the encryption scheme associated with an asset.<br>
	 * 
	 * @param - encryptionScheme :<br>
	 *        {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_CA}
	 *        or
	 *        {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_DRM}
	 *        or
	 *        {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_NONE}
	 * @throws - {@link IllegalArgumentException} : If encryption type is
	 *         invalid.
	 */
	public abstract void setContentEncryptionScheme (int encryptionScheme);

	/**
	 * Method to get the encryption scheme of an asset.
	 * 
	 * @return - <br>
	 *         {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_CA}
	 *         or
	 *         {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_VG_DRM}
	 *         or
	 *         {@link com.nds.epg.videoguard.ContentEncryptionScheme#CONTENT_ENCRYPTION_SCHEME_NONE}
	 * */
	public abstract int getContentEncryptionScheme();

	/**
	 * Sets the Catalog ID corresponding to the requested playback content.
	 * If Catalog ID is set to Playback Config using this API, then an additional parameter "catalogueId" gets appended to the 
	 * Delivery Parameters Fetch URL.
	 * 		Delivery Params URL without Catalog ID: http://10.126.2.102:5600/cmdc/content/programid%3A%2F%2F1308622856~programid%3A%2F%2F58720264/11/uri?
	 *		Delivery Params URL with Catalog ID: http://10.126.2.102:5600/cmdc/content/programid%3A%2F%2F1308622856~programid%3A%2F%2F58720264/11/uri?catalogueId=2000
	 * @param - catalogId
	 */	
	public abstract void setCatalogId(int catalogId);

	/**
	 * Returns the Catalog ID associated with the requested playback content.
	 * 
	 * @param - catalogId
	 */		
	public abstract int getCatalogId(); 	
	/**
	 * Returns TRUE if the event is a CATCHUP event
	 * 
	 * @param isCatchup
	 *            TRUE/FALSE
	 */
	public abstract boolean isCatchup();

	/**
	* Set the catchup flag associated with the requested play back content.
	* Based on the catchup flag,content url is fetched from CMDC and the same given to PRM to get the playback URL.  
	* 
	* @param catchup flag
	*/
	public abstract void setCatchup(boolean catchup); 
}
