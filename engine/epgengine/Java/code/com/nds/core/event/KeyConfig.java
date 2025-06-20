/* ***************************************************************************
 *  Copyright (c) 2008  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  com.nds.core.event
 *  File Name           :  KeyConfig.java
 *  Author              :  Ajith J
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.event;

/**
 * Class <code>KeyConfig</code> allows application to get lower layer key
 * configuration through engine. From this object application can query and
 * update the key Repeat Period and key latency duration for repeat key. <br>
 * <br>
 * 1. To get the current <code>KeyConfig</code> object application can use
 * {@link CoreEventManager#getKeyConfig()} .<br>
 * 2. To Set the <code>KeyConfig</code> object application can use
 * {@link CoreEventManager#setKeyConfig(KeyConfig)}. <br>
 * 3. This configuration can reset to default client specified values by calling
 * {@link CoreEventManager#resetKeyConfigToDefault()}
 * 
 * Ones set the repeat period and latency is applicable to to all types of key
 * pressed and all keys will be considered as repeat keys.
 * 
 * Note: This class should only be used when enhanced key feature is disabled.
 * 
 * @see CoreEventManager
 */

public class KeyConfig {
	/* Key repeat latency */
	int keyLatency;

	/* Key repeat period */
	int keyDuration;

	/*  * public constructor */
	protected KeyConfig() {
		this.keyLatency = 0;
		this.keyDuration = 0;
	}

	/**
	 * Method to get delay duration for repeat key. Repeat key duration will be
	 * in milliseconds.
	 */
	public int getKeyDuration() {
		return (this.keyDuration);
	}

	/**
	 * Method to get latency for repeat key in milliseconds.This info tells
	 * first delay when repeat key gets detected.
	 */
	public int getKeyLatency() {
		return (this.keyLatency);
	}

	/**
	 * Set the repeat period in milliseconds.
	 * 
	 * @throws IllegalArgumentException
	 *             : If passed key duration is not proper.
	 */
	public void setKeyDuration(final int keyDuration) throws IllegalArgumentException {
		if (keyDuration < 0) {
			throw new IllegalArgumentException();
		}
		this.keyDuration = keyDuration;
	}

	/**
	 * Set the key latency in milliseconds.
	 * 
	 * @throws IllegalArgumentException
	 *             : If passed key latency is not proper.
	 */
	public void setKeyLatency(final int keyLatency) throws IllegalArgumentException {
		if (keyLatency < 0) {
			throw new IllegalArgumentException();
		}
		this.keyLatency = keyLatency;
	}

}
