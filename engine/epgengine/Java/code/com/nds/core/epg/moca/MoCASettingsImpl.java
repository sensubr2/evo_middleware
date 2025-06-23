/*****************************************************************************
 *  
 *  Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        :  EPG Engine
 *  Task/Module Name    :  com.nds.core.epg.moca
 *  File Name           :  MoCASettingsImpl.java
 *  Author              :  Lakshmi Shama
 *  Originated          :
 *
 ******************************************************************************/
package com.nds.core.epg.moca;

import com.nds.epg.moca.MoCAConstants;
import com.nds.epg.moca.MoCASettings;

/**
 * <p>
 * <code>MoCASettingsImpl</code> Interface gives the MoCA Settings related
 * information.
 * </p>
 */

public class MoCASettingsImpl implements MoCASettings {

	/**
	 * Default Mask value for no change
	 */
	public static final int MOCA_SETTINGS_MASK_NONE = 0x0000;

	/**
	 * MoCA Mask value for Bridge Status change
	 */
	public static final int MOCA_SETTINGS_MASK_BRIDGE_MODE = 0x0001;

	/**
	 * MoCA Mask value for Encryption Status change
	 */
	public static final int MOCA_SETTINGS_MASK_ENCRYPTION_MODE = 0x0002;

	/**
	 * MoCA Mask value for Password change
	 */
	public static final int MOCA_SETTINGS_MASK_PASSWORD = 0x0004;

	/**
	 * Bridge Mode Indicates the STB will act as bridge
	 */
	public static final int MOCA_BRIDGE_MODE_DISABLED = 0;

	/**
	 * Bridge Mode Indicates the STB will not act as bridge
	 */
	public static final int MOCA_BRIDGE_MODE_ENABLED = 1;

	/**
	 * Moca Password Byte array of number i.e password should be only numbers
	 */
	private byte[] password;

	/**
	 * Holds the MoCA Settings mask i.e. what all filters are requested by
	 * application
	 * 
	 */
	private int MoCASettingsMask = 0x0000;

	/**
	 * Bridge Mode Indicates the STB will act as bridge
	 */
	private int bridgeMode;

	/**
	 * Encryption Status Indicates encryption is required for Moca setup
	 */
	private int encryptionMode;

	protected MoCASettingsImpl() {
		MoCASettingsMask = MOCA_SETTINGS_MASK_NONE;
		bridgeMode = MOCA_BRIDGE_MODE_DISABLED;
		encryptionMode = MoCAConstants.ENCRYPTION_MODE_DISABLED;
		password = new byte[0];
	}

	/**
	 * Get MoCA Bridge Mode
	 */
	public boolean isBridgeModeEnabled() {
		return this.bridgeMode == MOCA_BRIDGE_MODE_ENABLED ? true : false;
	}

	/**
	 * enable MoCA Bridge mode
	 * 
	 * Bridge mode to be set
	 */
	public void enableBridgeMode() {
		this.MoCASettingsMask |= MOCA_SETTINGS_MASK_BRIDGE_MODE;
		this.bridgeMode = MOCA_BRIDGE_MODE_ENABLED;
	}

	/**
	 * disable MoCA Bridge mode
	 * 
	 * Bridge mode to be set
	 */
	public void disableBridgeMode() {
		this.MoCASettingsMask |= MOCA_SETTINGS_MASK_BRIDGE_MODE;
		this.bridgeMode = MOCA_BRIDGE_MODE_DISABLED;
	}

	/*
	 * Return the Encryption mode
	 */
	public int getEncryptionMode() {
		return this.encryptionMode;
	}

	/*
	 * Setting the Encryption mode
	 */
	public void setEncryptionMode(int enabled) {
		this.MoCASettingsMask |= MOCA_SETTINGS_MASK_ENCRYPTION_MODE;
		this.encryptionMode = enabled;
	}

	/*
	 * Return the Moca password
	 */
	public byte[] getPassword() {
		return password;
	}

	/*
	 * Setting the Moca Password
	 */
	public void setPassword(byte[] password) throws IllegalArgumentException {
		if (password == null || password.length < MoCAConstants.PASSWORD_MIN_LENGTH
				|| password.length > MoCAConstants.PASSWORD_MAX_LENGTH) {
			throw new IllegalArgumentException();
		} else {
			this.MoCASettingsMask |= MOCA_SETTINGS_MASK_PASSWORD;
			this.password = password;
		}
	}
}