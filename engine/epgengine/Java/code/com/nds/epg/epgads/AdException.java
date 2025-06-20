/* ******************************************************************************
 *           Copyright (c) 2011       : NDS - News Digital Systems              *
 *                                                                              *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L               *
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.        *
 * without whose prior written permission its contents must not be published,   *
 * adapted or reproduced in any form or disclosed or issued to any third party. *
 ********************************************************************************
 *                                                                              *
 *  Project Name        :  DynamicLite                                          *
 *  Task/Module Name    :  com.nds.epg.epgads                                   *
 *  File Name           :  AdException.java                                     *
 *  Author              :  Mohan Ramanan                                        *
 *  Originated          :                                                       *
 *                                                                              *
 *  Description         :  Interface to deal with EPG Advertisement             *
 *                      :                                                       *
 *                                                                              *
 ********************************************************************************
 *                                                                              *
 *  Last Modification  (Ref. PVCS for Modification History)                     *
 *  -------------------------------------------------------                     *
 *                                                                              *
 ****************************************************************************** */


package com.nds.epg.epgads;

import com.nds.buildconfig.BuildConfig;

/**
 * AdException is raised if application tries to get Ad asset
 * When there is no ad info available for the requested zone.
 */
public class AdException extends Exception {

    /**
     * Exception ID
     */
    private int exceptionID;

    /**
     * AdException raised when update is not available.
     */
    public static final int NO_AD_AVAILABLE = 1;

    /**
     * AdException raised when ad acquistion is not able to initiate.
     */
    public static final int NOT_ABLE_TO_START_AD_ACQUISITION = 2;

    /**
     * AdException raised when there is no Link.
     */
    public static final int NO_LINK_AVAILABLE= 3;

    /**
     * Constructs a AdException object
     */
    public AdException() {
        super();
    }

    public AdException(final int exceptionId, final String message) {
        super(message);
        this.exceptionID = exceptionId;
    }

    public AdException(final int exceptionId) {
        this.exceptionID = exceptionId;
    }

    /**
     * Gets the Exception Id of the exception that was thrown
     *
     * @return int identifier
     */
    public int getExceptionId() {
        return this.exceptionID;
    }

    /**
     * Gets the error message of the id specified
     *
     * @param exceptionID
     *            exception identifier
     *
     * @return String message
     */
    public static String getMessage(final int exceptionID) {

        String ErrMsg = null;

        if (BuildConfig.IS_DEBUG_BUILD){
            switch (exceptionID) {
            case NO_AD_AVAILABLE:
                ErrMsg = "NO_AD_AVAILABLE";
                break;
            case NOT_ABLE_TO_START_AD_ACQUISITION:
                ErrMsg = "NOT_ABLE_TO_START_AD_ACQUISITION";
                break;
            case NO_LINK_AVAILABLE:
                ErrMsg = "NO_LINK_AVAILABLE";
                break;

            default:
                ErrMsg = "Incorrect Exception ID";
                break;
            }
        }

        return ErrMsg;
    }

}

