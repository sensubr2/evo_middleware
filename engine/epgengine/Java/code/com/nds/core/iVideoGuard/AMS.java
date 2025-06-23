/* ***************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Krakatoa 2
*  Task/Module Name    :  Audience Measurement System (AMS)
*  File Name           :  AMS.java
*  Author              :  Will Gibson
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   gibsonw  $$Date:   Sep 05 2003 10:13:16  $
*
******************************************************************************/

package com.nds.core.iVideoGuard;
//[FEATURE_IVG_START]//

/**
 * <P>The Audience Measurement System (AMS) object provides the ability for an
 * interactive application to record usage activities.</P>
 */
public final class AMS
{
    private static final int MAX_LOG_DATA_LENGTH  = 16;

    /* Supported native actions */
    private static final int ACTION_WRITE_AMS_LOG = 1;

    private static native int doNativeAction(int action, byte[] data);

    /**
     * Writes data to an AMS log.
     *
     * @param   appId   Application ID. This must be a value in the range 0 - 65535.
     * @param   flags   Flags. This must be a value in the range 0 - 255.
     * @param   data    Byte array of data to log. Data limit is 16 bytes. 
     *
     * @throws  IVGActionFailedException
     * @throws  IVGInvalidParametersException
     */
    public static void writeAmsLog(int appId, int flags, byte[] data)
    {
        if (((appId & 0xFFFF0000) == 0) &&
            ((flags & 0xFFFFFF00) == 0) &&
            (data.length <= MAX_LOG_DATA_LENGTH))
        {
            /* Size the native data buffer so that it is large enough to hold the
               application ID (2 bytes), flags (1 byte) and data (up to 8 bytes). */
            byte[] nativeData = new byte[3 + data.length];

            /* Application ID */
            nativeData[0] = (byte)((appId & 0x0000FF00) >> 8);
            nativeData[1] = (byte)(appId & 0x000000FF);

            /* Flags */
            nativeData[2] = (byte)(flags & 0x000000FF);

            /* Data */
            for (int i = 0; i < data.length; i++)
            {
                nativeData[i + 3] = data[i];
            }

            /* Call the native interface */
            final int status = doNativeAction(ACTION_WRITE_AMS_LOG, nativeData);

            if (status == -1)
            {
                throw new IVGActionFailedException();
            }
        }
        else
        {
            throw new IVGInvalidParametersException();
        }
    }
}
//[FEATURE_IVG_END]//