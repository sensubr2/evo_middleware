/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
******************************************************************************
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms of the
*  licence that you have entered into with NDS Limited.
*
*  Use of this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property rights
*  that may be incorporated with this material.
*
******************************************************************************
*
*  Project Name:
*  Task/Module Name:   Caption Stub Procedures
*  File Name:          ccstubs.c
*  Author:             Paul Marshall
*  Creation Date:      20th May 2005
*
*  Description:        Provided stub procedures for HDI level interface.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*----------------------------------------------------------------------------*
*
*  $Revision:   1.1  $$Author:   cerqueia  $$Date:   Apr 13 2007 13:11:48  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"

#include "hdistill.h"
#include "hdivideo.h"


/* Local CONSTANT  Definitions */

/* Local ENUM-TYPE Definitions */

/* Local VARIABLE  Declarations */

/* Local PROTOTYPE Declarations */



/****************************************************************************
 *  CORE Request for Video User Data Transfer
 ****************************************************************************
 *  Called by drivers to request a circular buffer region into which new
 *  video user data data can be copied.
 *  Input Parameters:
 *    Decoder    - Video decoder number (always 0 for Core 3.1)
 *    Data_Field - States user data field contained in a video_sequence
 *    Extn_Len   - Number of bytes of picture coding extension data
 *    User_Len   - Number of bytes of video user data
 *    BufParmPtr - pointer to video user data buffer
 ****************************************************************************/
HDI_STATUS  CORERequestVideoUserDataTransferXt (DEVICE_NO               Decoder,
                                                VIDEO_USER_DATA         Data_Field,
                                                USHORT                  Extn_Len,
                                                USHORT                  User_len,
                                                VIDEO_USER_DATA_BUFFER* BufParmPtr)
{
   HDI_STATUS  transfer_result = FEATURE_NOT_IMPLEMENTED;

   return  transfer_result;
}

/****************************************************************************
 *  CORE Video User Data Transferred
 ****************************************************************************
 *  Called by drivers to indicate that the data has now been copied into the
 *  specified region of the buffer.  Sends a notification event to the SDF
 *  task so that the data can be further processed.
 *  Input Parameters:
 *    Decoder    - Video decoder number
 *    Data_Field - States user data field contained in a video_sequence
 ****************************************************************************/
HDI_STATUS  COREVideoUserDataTransferredXt (DEVICE_NO        Decoder,
                                            VIDEO_USER_DATA  Data_Field)
{
   HDI_STATUS  transferred_result = FEATURE_NOT_IMPLEMENTED;

   return  transferred_result;
}

