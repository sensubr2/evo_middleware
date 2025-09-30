/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Core AMS support
*  File Name           :  amsapi.h
*  Author              :  N Azani (IL) (checked in by R Barnes)
*  Originated          :  19/05/03
*
*  Description         :  AMS API function prototypes.....
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   BARNESR  $$Date:   Jun 23 2003 18:51:50  $
*
******************************************************************************/

#ifndef AMS_AMSAPI_H
#define AMS_AMSAPI_H




/*Init the AMS component*/
AMS_STATUS AMS_Init(XUCHAR priority);

/*Get the version number: the 4 high bits is the high version number and the 4 low bits are the low version number*/
AMS_STATUS AMS_GetDebugVersionNumber(XUSHORT* ams_version);


/*4.    Event Sending Interface*/
/*Reports an event to the AMS.*/
AMS_STATUS AMS_Event(Component      component_name,
                        EventMode   mode,
                        XUSHORT     info_length,
                        void *      event_info);


/*5.2.    STORAGE MANAGEMENT INTERFACE*/
/*Operation on the disk*/
/*Open file*/
AMS_STATUS AMS_Open(XCHAR   *file_name,
                        FileOpenMode        mode,
                        XULONG              max_file_size,
                        FileHandle          *handle);

/*Close file*/
AMS_STATUS AMS_Close(FileHandle handle);

/*Read from file*/
AMS_STATUS AMS_Read(FileHandle handle,
                            XUSHORT    *length,
                            void       *buffer);

/*Write to file*/
AMS_STATUS AMS_Write (FileHandle     handle,
                            XUSHORT  length,
                            void     *buffer);

/*Seek in the file*/
AMS_STATUS AMS_Seek (FileHandle     handle,
                            XUCHAR  origion,
                            XULONG  offset);

/*Delete*/
AMS_STATUS AMS_Delete (XUCHAR  *file_name);




/*6.    Call back to headend executer*/
/*8.    Middleware Interface*/


/*This function called by the middleware timer to awaken the AMS task.*/
AMS_STATUS AMS_TimerAwake(void    *data);


/*This function sets the system timer to awake the AMS Logger after a timeout ( in milliseconds ).*/
AMS_STATUS AMS_SetTimer(XULONG    time_offset,
                        AMS_TimerAwake_F    awake_function_ptr,
                        void    *data);



/*This function gets the current time.*/
AMS_STATUS AMS_GetCurrentTime(XULONG    *ams_time);



/*9.    Card Information*/

/*This function called by the AMS for getting the card id and indicate if it is paired.*/
AMS_STATUS AMS_GetCardId(XUCHAR *card_id);


/*This function called by the AMS for getting the bouquet id.*/
AMS_STATUS AMS_GetBouquetId(XUCHAR *bouquet_id);



/*******************************************************************************
 *
 *  Function Name : AMS_GetCurrentTimeStamp
 *  Description   : This function provides the current time for the AMS
 *                  component.  This is supplied as UTC time represented as
 *                  a 32-bit TIME_STAMP value. Timestamps are stored as seconds since 01-Jan-1970,
 *                  so WILL WRAPAROUND SOMETIME DURING 2106.
 *
 *  Parameters    : time - Pointer to data to set to the correct time.
 *
 *  Changes       :
 *  Returns       : AMS_SUCCEEDED - Time was returned succesfully
 *                  AMS_ERROR_FAILURE - Either 'time' was null or could
 *                  not determine the current time.
 *
 ******************************************************************************/

AMS_STATUS AMS_GetCurrentTimeStamp(XULONG *ams_time);

/* CQ1121174: Prototypes of API's can be added only in API header files 
* Removed the API prototypes from here as it is already available in apiams.h */

#endif /*AMS_AMSAPI_H*/

