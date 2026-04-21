/* ******************************************************************************
 *  Copyright (c) 2026 Synamedia. All rights reserved.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any
 *  third party.
 *
 ******************************************************************************
 *
 *  Project Name        :  EpgEngine
 *  Task/Module Name    :  com.nds.epg.hdmicec
 *  File Name           :  HdmiCec.java
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.epg.hdmicec;

import com.nds.core.FeatureNotSupportedException;
import com.nds.core.epg.hdmicec.HdmiCecImpl;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * The <code>HdmiCec</code> abstract class provides access to HDMI CEC settings.
 * It exposes getter and setter methods for the CEC master enable and
 * One-Touch Play enable flags.
 */
public abstract class HdmiCec {

    private static HdmiCec instance = null;

    /**
     * Returns a singleton instance of <code>HdmiCec</code>.
     *
     * @return singleton instance
     */
    public static HdmiCec getInstance() {
        if (instance == null) {
            instance = new HdmiCecImpl();
        }
        return instance;
    }

    /**
     * Returns the current CEC master enable state.
     *
     * @return {@code true} if CEC is enabled, {@code false} otherwise.
     * @throws PersistentStoreException if NVRAM read fails.
     */
    public abstract boolean isEnabled() throws PersistentStoreException;

    /**
     * Sets the CEC master enable state.
     *
     * @param enable {@code true} to enable CEC, {@code false} to disable.
     * @return 0 on success, non-zero on failure.
     * @throws PersistentStoreException if NVRAM write fails.
     */
    public abstract int setEnabled(boolean enable) throws PersistentStoreException;

    /**
     * Returns the current One-Touch Play enable state.
     *
     * @return {@code true} if One-Touch Play is enabled,
     *         {@code false} otherwise.
     * @throws PersistentStoreException if NVRAM read fails.
     */
    public abstract boolean isOneTouchPlayEnabled() throws PersistentStoreException;

    /**
     * Sets the One-Touch Play enable state.
     *
     * @param enable {@code true} to enable One-Touch Play,
     *               {@code false} to disable.
     * @return 0 on success, non-zero on failure.
     * @throws PersistentStoreException if NVRAM write fails.
     */
    public abstract int setOneTouchPlayEnabled(boolean enable) throws PersistentStoreException;
}
