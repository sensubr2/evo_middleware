/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  App Engine
*  Task/Module Name    :  File manager for Multi Process
*  File Name           :  filemgr.h
*  Author              :  Akash R
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef FILEMGR_H
#define FILEMGR_H

/*****************************************************************************
*
* Function Name :   FM_EventHandler
*
* Description   :   Callback function which handles filemanager related information
*
* Parameters    :   [in] event - Type
                    [in] payload - which contains the desription of the event.
*
* Returns       :   STATUS - OK for success, others for failure
*****************************************************************************/
STATUS FM_EventHandler(ULONG event, void *payload);

/*****************************************************************************
*
* Function Name :   FM_Read
*
* Description   :   Read the Requested File
*
* Parameters    :   [in] mask_id - Engine file handler
*                          [out] buffer - buffer to read
*                         [in] bytes_to_read - Size of the file to read
*                         [out] bytes_read - size of the file read
*
* Returns       :  SUCCESS - File closed successfully.
                        ERROR - Error on File Close
*****************************************************************************/
STATUS FM_Read(OBJ_TAG object_tag, UBYTE *buffer, ULONG bytes_to_read, ULONG *bytes_read);

/*****************************************************************************
*
* Function Name :   FM_Close
*
* Description   :   Close the Requested File
*
* Parameters    :   [in] mask_id - Engine file handler
*
* Returns       :  SUCCESS - File closed successfully.
                        ERROR - Error on File Close
                        STATUS_NOT_HANDLED - It is not a DVB URL File.
*****************************************************************************/
STATUS FM_Close(OBJ_TAG object_tag);

/*****************************************************************************
*
* Function Name :   FM_Open
*
* Description   :   Open the Requested File
*
* Parameters    :   [in] object_name
*                   [in] mode
*                   [in] size - Size of the file to read
*                   [out] object_tag - handler
*
* Returns       :  SUCCESS - File closed successfully.
                        ERROR - Error on File Close
*****************************************************************************/
STATUS FM_Open(const UBYTE *object_name, UBYTE *open_mode, ULONG size, OBJ_TAG *object_tag);


#endif /* !FILEMGR_H */

