/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  EPG
 *  Task/Module Name    :  com.nds.core.event
 *  File Name           :  EnhancedkeyConfig.java
 *  Author              :  Ajith J
 *  Description         :  This class provides interface between native and EPG for
 *						  Enhanced Long/Repeat key feature
 ******************************************************************************/

package com.nds.core.event;

/**
 * Class <code>EnhancedKeyConfig</code> allows application to get Enhanced key
 * configuration from engine. From this object application can query and update
 * the key type, key duration (i.e. long/repeat key duration) or latency
 * duration for repeat key. <br>
 * <br>
 * 1. To get the <code>EnhancedKeyConfig</code> object for a given key code
 * application can use {@link CoreEventManager#getEnhancedKeyConfig(int keyCode)}
 * .<br>
 * 2. To Set the <code>EnhancedKeyConfig</code> object for a given key code
 * application can use
 * {@link CoreEventManager#setEnhancedKeyConfig(EnhancedKeyConfig)}. <br>
 * 3. This configuration can be taken by application at boot up by querying
 * {@link CoreEventManager#getEnhancedKeyConfig(int keyCode)}from default
 * configuration defined in engine.Default configuration is client specific and
 * statically configured.
 * 
 * @see CoreEventManager
 */
public class EnhancedKeyConfig extends KeyConfig {
	/*
	 * Enhanced key code
	 */
	public int keyCode;
	/*
	 * Key type Long or Repeat or Normal.
	 */
	private int keyType;

	/*   * public constructor */
	public EnhancedKeyConfig(final int keyCode) {
		this.keyCode = keyCode;
	}

	/* Default constructor with protected scope 
	protected EnhancedKeyConfig() {
	}*/

	/**
	 * Method to get key code associated with this key configuration object. It
	 * will return the key code i.e {@link CoreEventCodes}.
	 */
	public int getKeyCode() {
		return (this.keyCode);
	}

	/**
	 * Method to get the type of key. {i.e LONG/REPEAT/NORMAL}. Application can
	 * call this method to know the key type which will be
	 * {@link CoreKeyEvent#KEY_TYPE_LONG} for long keys,
	 * {@link CoreKeyEvent#KEY_TYPE_REPEAT} for repeat keys,
	 * {@link CoreKeyEvent#KEY_TYPE_NONE} for normal keys. <br>
	 * NOTE :- Key type NONE is applicable if client configuration has key
	 * defined with behavior normal.
	 */
	public int getKeyType() {
		return (this.keyType);
	}

	/**
	 * Method to set key type.
	 * 
	 * @param keyType
	 *            : it must be one among {@link CoreKeyEvent#KEY_TYPE_LONG} or
	 *            {@link CoreKeyEvent#KEY_TYPE_REPEAT}or
	 *            {@link CoreKeyEvent#KEY_TYPE_NONE}.
	 * 
	 * @throws IllegalArgumentException
	 *             : If passed key type is not proper.
	 */
	public void setKeyType(final int keyType) throws IllegalArgumentException {
		if ((keyType == CoreKeyEvent.KEY_TYPE_LONG)
				|| (keyType == CoreKeyEvent.KEY_TYPE_REPEAT)
				|| (keyType == CoreKeyEvent.KEY_TYPE_NONE)) {
			this.keyType = keyType;
		} else {
			throw new IllegalArgumentException();
		}
	}

}
