/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.epg.moca
 *  File Name           :  MoCASettings.java
 *  Author              :  LakshmiShama
 *  Originated          :
 *
 *************************************************************************************/

package com.nds.epg.moca;

/**
 * Interface gives the MoCA Settings related information.
 */

public interface MoCASettings {

	/**
	 * Method to know whether STB working in bridge mode or not
	 * 
	 * @return true if bridge mode is enabled else false
	 */
	public boolean isBridgeModeEnabled();

	/**
	 * Enable bridge mode. If bridge mode is enabled box will act as bridge
	 * between MoCA and Ethernet
	 */
	public void enableBridgeMode();

	/**
	 * Disable bridge mode. STB will fallback to last set return path(whatever
	 * return path was before #enableBridgeMode())
	 */
	public void disableBridgeMode();

	/**
	 * Method to get encryption mode
	 * 
	 * @return current encryption mode used. Supported values are
	 *         {@link #MoCAConstants.MOCA_ENCRYPTION_MODE_ENABLED}
	 *         {@link #MoCAConstants.MOCA_ENCRYPTION_MODE_DISABLED}
	 */
	public int getEncryptionMode();

	/**
	 * Method to set encryption mode
	 * 
	 * If encryption mode selected is {@link #MoCAConstants.MOCA_ENCRYPTION_MODE_ENABLED} then
	 * password is mandatory.Password should be set using
	 * {@link #setPassword(byte[]) method
	 * 
	 * If Encryption is disabled password will be ignored for network
	 * connection.
	 * 
	 * @param mode
	 *            Encryption Mode to be set. Supported values are
	 *            {@link #MoCAConstants.MOCA_ENCRYPTION_MODE_ENABLED}
	 *            {@link #MoCAConstants.MOCA_ENCRYPTION_MODE_DISABLED}
	 */
	public void setEncryptionMode(int mode);

	/**
	 * Get MoCA Password. 1. Empty byte array will be returned in case of
	 * password not set.
	 * 
	 * 2. Byte array with MAX length will be returned after changing encryption
	 * to enabled from disabled.
	 * 
	 * @return MoCA Password
	 */
	public byte[] getPassword();

	/**
	 * Set MoCA Password
	 * 
	 * @param password
	 *            If invalid password is set
	 * @throws IllegalArgumentException when password is 
	 *             - null/or empty
	 *             - lesser than minimum length
	 *             - greater than maximum length
	 */
	public void setPassword(byte[] password) throws IllegalArgumentException;
}
