/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems       		*
 *                                                                       		*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L        		*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd. 		*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.epg.stream								*
 *  File Name           :  PlaybackConfigImpl.java    							*
 *  Author              :  Ruchi D												*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Play back Configuration Implementation				*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 ****************************************************************************** */

package com.nds.core.epg.stream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.stream.PlaybackConfig;
import com.nds.epg.videoguard.ContentEncryptionScheme;;
/**
 * <p>
 * Extended play back configuration.
 * </p>
 * <p>
 * PlayBack configuration contains the parameters which can be configured e.g.
 * Speed/position/offset/preview mode.While using the extended play back EPG can
 * needs to set all the parameters according to their requirement. The values set
 * are only valid for one play back session
 * </p>
 * <p>
 * Get/Set API's for version, play position, play back offset, play back speed,
 * and preview mode. The value set are valid for only one play back session
 * </p>
 */

public class PlaybackConfigImpl extends PlaybackConfig {

	private static final int NORMAL_PLAYABCK_SPEED = 1000;
	private static final int PLAYBACK_POSITION_START = 0;

	/**
	 * Playback config none Mask set.
	 */
	private static final int PB_CONFIG_NONE_MASK = 0x00;
	/**
	 * Playback config mask set to speed.
	 */
	private static final int PB_CONFIG_SPEED_MASK = 0x01;
	/**
	 * Playback config mask set to offest.
	 */
	private static final int PB_CONFIG_OFFSET_MASK = 0x02;
	/**
	 * Playback config mask set to position.
	 */
	private static final int PB_CONFIG_POSITION_MASK = 0x04;
	/**
	 * Playback config mask set to preview mode.
	 */
	private static final int PB_CONFIG_PREVIEW_MODE_MASK = 0x08;
	/**
	 * Playback config mask set to led mode.
	 */
	private static final int PB_CONFIG_LED_MODE_MASK = 0x10;
	/**
	 * Playback config mask set to FECM.
	 */
	private static final int PB_CONFIG_FECM_MASK = 0x20;
	/**
	 * Playback config mask set to offer id.
	 */
	private static final int PB_CONFIG_OFFER_ID_MASK = 0x40;
	/**
	 * Playback config mask set to encryption scheme.
	 */
	private static final int PB_CONFIG_ENCRYPTION_SCHEME_MASK = 0x80;
	/**
	 * Playback config mask set to Catalog Id
	 */
	private static final int PB_CONFIG_CATALOG_ID_MASK = 0x200;	

	/*
	 * Playback config mask set to CatchUp.
	 */
	private static final int PB_CONFIG_CATCHUP_MASK = 0x400;
	private byte[] fecm;
	
	private long offerId;
	
	/* Represents the Catalog ID associated with the requested playback content.
	 * Catalog ID is required in CMDC server to identify the requested playback content.
	 */
	private int catalogId;
	
	/*
	 * determines the play back speed
	 */
	private int speed;

	/*
	 * Offset position from which play back should start.
	 */
	private int offset;

	/*
	 * position in milliseconds from the offset position.
	 */
	private int position;

	/*
	 * LED mode.
	 */
	private int ledMode;

	private int encryptionScheme;

	private int pbConfigMask;
	
	private boolean previewMode;	
	private boolean catchup;

	public PlaybackConfigImpl() {
		this.speed = NORMAL_PLAYABCK_SPEED;
		this.offset = PLAYBACK_OFFSET_START;
		this.position = PLAYBACK_POSITION_START;
		this.ledMode = LED_MODE_ON;
		this.previewMode = false;
		this.pbConfigMask = PB_CONFIG_SPEED_MASK | PB_CONFIG_OFFSET_MASK
				| PB_CONFIG_POSITION_MASK | PB_CONFIG_PREVIEW_MODE_MASK
				| PB_CONFIG_LED_MODE_MASK | PB_CONFIG_CATCHUP_MASK ;
		this.fecm = null;
		this.offerId = 0;
		this.encryptionScheme = ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE;
	}

	/**
	 * Get the play back speed.
	 * 
	 * @return speed
	 */
	public int getSpeed() {
		return this.speed;
	}

	/**
	 * Set the play back speed.
	 * 
	 * @param int speed
	 */
	public void setSpeed(final int speed) {
		this.speed = speed;
		this.pbConfigMask |= PB_CONFIG_SPEED_MASK;
	}

	/**
	 * Get the play back offset.
	 * 
	 * @return offset
	 */
	public int getOffset() {
		return this.offset;
	}

	/**
	 * Set the play back offset.
	 * 
	 * @param int offset
	 * @throws InvalidParameterException
	 */
	public void setOffset(final int offset) throws InvalidParameterException  {
		if ((offset < PLAYBACK_OFFSET_START)
				|| (offset > PLAYBACK_OFFSET_CURRENT)) {
			throw new InvalidParameterException(0, "Invalid Offset ");
		}
		this.offset = offset;
		this.pbConfigMask |= PB_CONFIG_OFFSET_MASK;
	}

	/**
	 * Get the play back position.
	 * 
	 * @return position
	 */
	public int getPosition() {
		return this.position;
	}

	/**
	 * Set the play back position.
	 * 
	 * @param mode
	 */
	public void setPosition(final int position) {
		this.position = position;
		this.pbConfigMask |= PB_CONFIG_POSITION_MASK;
	}

	/**
	 * Get the play back position.
	 * 
	 * @return
	 */
	public boolean getPreviewMode() {
		return this.previewMode;
	}

	/**
	 * Set the Preview Mode.
	 * 
	 * @param previewMode
	 */
	public void setPreviewMode(final boolean previewMode) {
		this.previewMode = previewMode;
		this.pbConfigMask |= PB_CONFIG_PREVIEW_MODE_MASK;
	}

	public int getLEDMode() {
		return this.ledMode;
	}

	public void setLEDMode(final int ledMode) {
		if ((ledMode < PlaybackConfig.LED_MODE_OFF)
				|| (ledMode > PlaybackConfig.LED_MODE_DEMO)) {
			throw new IllegalArgumentException();
		}
		this.ledMode = ledMode;
		this.pbConfigMask |= PB_CONFIG_LED_MODE_MASK;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.PlaybackConfig#setOfferId(int)
	 */
	public void setOfferId(final long offerId) {

		if (offerId < 0){
			throw new IllegalArgumentException();			
		}
		
		this.offerId = offerId;
		this.pbConfigMask |= PB_CONFIG_OFFER_ID_MASK;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.PlaybackConfig#getOfferId()
	 */
	public long getOfferId() {
		return this.offerId;
	}

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.stream.PlaybackConfig#setCatalogId(int)
	 */
	public void setCatalogId(int catalogId) {									
		this.catalogId = catalogId;
		this.pbConfigMask |= PB_CONFIG_CATALOG_ID_MASK;
	}	

	/*
	 * (non-Javadoc)
	 *
	 * @see com.nds.epg.stream.PlaybackConfig#getCatalogId(int)
	 */	
	public int getCatalogId() { 				  		
		return this.catalogId;							 	
	}	
	
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.PlaybackConfig#setFECM(byte[])
	 */
	public void setFECM(final byte[] fecm) {
		if (fecm == null) {
			throw new IllegalArgumentException();
		}
		this.fecm = fecm;
		this.pbConfigMask |= PB_CONFIG_FECM_MASK;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.PlaybackConfig#getFECM()
	 */
	public byte[] getFECM() {
		return this.fecm;
	}

	/*
		 * (non-Javadoc)
		 * 
		 * Check the catchup flag
	*/
	public boolean isCatchup() {
		return catchup;
	}

	/*
		 * (non-Javadoc)
		 * 
		 * Sets the catchup flag to player config.
	*/
	public void setCatchup(boolean catchup) {
		this.catchup = catchup;
		this.pbConfigMask |= PB_CONFIG_CATCHUP_MASK;
	}
	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.PlaybackConfig#setContentEncryptionScheme(int)
	 */
	public void setContentEncryptionScheme(final int encryptionType) {
		if ((encryptionType < ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_NONE)
				|| (encryptionType > ContentEncryptionScheme.CONTENT_ENCRYPTION_SCHEME_UNKNOWN)) {
			throw new IllegalArgumentException();
		}
		this.encryptionScheme = encryptionType;
		this.pbConfigMask |= PB_CONFIG_ENCRYPTION_SCHEME_MASK;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.epg.stream.PlaybackConfig#getContentEncryptionScheme()
	 */
	public int getContentEncryptionScheme() {
		return this.encryptionScheme;
	}
	
}
