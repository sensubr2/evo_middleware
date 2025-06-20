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
*  Project Name        :  series based ondemand service
*  Task/Module Name    :  com.nds.core.service.ProgramGroup class
*  File Name           :  ProgramGroupException.java
*  Author              :  Vinod Kumar Mishra
*  Originated          :  Vinod Kumar Mishra
*
******************************************************************************/

package com.nds.core.service;

/**
 * This exception is thrown if any error occurs while trying to perform search operation.
 */
public class ProgramGroupException extends RuntimeException
{
    /** Network connection is not available */
    public static final int PROGRAM_GROUP_ERROR_NO_IP_NETWORK_CONNECTION       = 1;

    /** Memory is not available for processing */
    public static final int PROGRAM_GROUP_MEMORY_REQUEST_ERROR                 = 2;

    /** An unknown error has occured */
    public static final int PROGRAM_GROUP_ERROR_UNKNOWN                        = 3;

    /** On demand server information is not set */
    public static final int PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_SET       = 4;

    /** On demand server is down or not available. */
    public static final int PROGRAM_GROUP_ERROR_ON_DEMAND_SERVER_NOT_AVAILABLE = 5;

    /** Specified search feature is not supported by the server.*/
    public static final int PROGRAM_GROUP_ERROR_FEATURE_NOT_SUPPORTED          = 6;

    /** TFTP request error. */
    public static final int PROGRAM_GROUP_TFTP_REQUEST_ERROR                   = 7;

    /*
     * The actual code associated with this exception.
     */
    private int errorCode;

    /**
     * Default constructor.
     */
    public ProgramGroupException()
    {
        super("ProgramGroupException:"+PROGRAM_GROUP_ERROR_UNKNOWN);
        errorCode = PROGRAM_GROUP_ERROR_UNKNOWN;
    }

    /**
     * Parametrized constructor.
     *
     * @param code - The error code. Must be one of constants specified in this class.
     *
     */
    public ProgramGroupException( int code )
    {
        super("ProgramGroupException:"+code);
        errorCode = code;
    }

    /**
     * Parametrized constructor.
     * @param code - The error code. Must be one of constants specified in this class.
     * @param msg - The exception msg.
     */
    public ProgramGroupException( int code, String msg )
    {
        super(msg);
        errorCode = code;
    }

    /**
     * Parametrized constructor. The error code would be set to VOD_ERROR_UNKNOWN
     * @param msg - The exception msg.
     */
    public ProgramGroupException( String msg )
    {
        super(msg);
        errorCode = PROGRAM_GROUP_ERROR_UNKNOWN;
    }


    /**
     * Gets the error code conveyed in this exception object.
     * @return int code - the error code.
     */
    public int getCode()
    {
        return errorCode;
    }
}
