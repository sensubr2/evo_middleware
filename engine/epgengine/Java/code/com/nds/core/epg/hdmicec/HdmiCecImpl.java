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
 *  Task/Module Name    :  com.nds.core.epg.hdmicec
 *  File Name           :  HdmiCecImpl.java
 *  Author              :
 *  Originated          :
 *
 ******************************************************************************/

package com.nds.core.epg.hdmicec;

import com.nds.epg.appbase.JNI;
import com.nds.epg.hdmicec.HdmiCec;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <code>HdmiCecImpl</code> provides the implementation for
 * <code>HdmiCec</code> abstract class.
 */
public class HdmiCecImpl extends HdmiCec {

    /**
     * Returns the current CEC master enable state.
     *
     * @return {@code true} if CEC is enabled, {@code false} otherwise.
     * @throws PersistentStoreException if the native call returns an error.
     */
    public boolean isEnabled() throws PersistentStoreException {
        int result = nativeIsEnabled();
        if (result == JNI.ERROR) {
            throw new PersistentStoreException(
                PersistentStoreException.NVRAM_GET_FAILED,
                "Failed to read CEC enabled state from NVRAM");
        }
        return result == JNI.TRUE;
    }

    /**
     * Sets the CEC master enable state.
     *
     * @param enable {@code true} to enable CEC, {@code false} to disable.
     * @return 0 on success, non-zero on failure.
     * @throws PersistentStoreException if the native call returns an error.
     */
    public int setEnabled(boolean enable) throws PersistentStoreException {
        int result = nativeSetEnabled(enable);
        if (result == JNI.ERROR) {
            throw new PersistentStoreException(
                PersistentStoreException.NVRAM_SET_FAILED,
                "Failed to write CEC enabled state to NVRAM");
        }
        return result;
    }

    /**
     * Returns the current One-Touch Play enable state.
     *
     * @return {@code true} if One-Touch Play is enabled,
     *         {@code false} otherwise.
     * @throws PersistentStoreException if the native call returns an error.
     */
    public boolean isOneTouchPlayEnabled() throws PersistentStoreException {
        int result = nativeIsOneTouchPlayEnabled();
        if (result == JNI.ERROR) {
            throw new PersistentStoreException(
                PersistentStoreException.NVRAM_GET_FAILED,
                "Failed to read CEC One-Touch Play state from NVRAM");
        }
        return result == JNI.TRUE;
    }

    /**
     * Sets the One-Touch Play enable state.
     *
     * @param enable {@code true} to enable, {@code false} to disable.
     * @return 0 on success, non-zero on failure.
     * @throws PersistentStoreException if the native call returns an error.
     */
    public int setOneTouchPlayEnabled(boolean enable) throws PersistentStoreException {
        int result = nativeSetOneTouchPlayEnabled(enable);
        if (result == JNI.ERROR) {
            throw new PersistentStoreException(
                PersistentStoreException.NVRAM_SET_FAILED,
                "Failed to write CEC One-Touch Play state to NVRAM");
        }
        return result;
    }

    private native int nativeIsEnabled();
    private native int nativeSetEnabled(boolean enable);
    private native int nativeIsOneTouchPlayEnabled();
    private native int nativeSetOneTouchPlayEnabled(boolean enable);
}
