/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  OFS Client                                          *
*  Task/Module Name    :  File Interface                                      *
*  File Name           :  dlfile.h                                            *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  FFS/BFS via OFS                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#ifndef _DL_FILE_H_
#define _DL_FILE_H_

/* Core Includes */
#include "apiofs.h"

/*----------------------- Defines --------------------------*/

/*----------------------- Enumerations --------------------------*/

/*----------------------- Structures --------------------------*/

/*----------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: DLFILE_OFSOpen                                          */
/*                                                                   */
/* Description:Read a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - File Name                                        */
/*             OUT - Object Tag                                      */
/*             IN,OUT - File Size                                    */
/*             IN - TRUE:Read Mode FALSE: Write Mode                 */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLFILE_OFSOpen(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode);

/*********************************************************************/
/* Function: DLFILE_OFSRead                                          */
/*                                                                   */
/* Description:Read a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*             OUT - Pointer to file data                            */
/*             IN,OUT - File Size                                    */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLFILE_OFSRead(_in_ OBJ_TAG objtag, _out_ UBYTE *file_data, _in_out_ ULONG *file_size);

/*********************************************************************/
/* Function: DLFILE_OFSWrite                                         */
/*                                                                   */
/* Description:Write a file into OFS                                 */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*             IN - File Data                                        */
/*             IN - File Size                                        */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLFILE_OFSWrite(_in_ OBJ_TAG objtag, _in_ const UBYTE *file_data, _in_ ULONG file_size);

/*********************************************************************/
/* Function: DLFILE_OFSClose                                         */
/*                                                                   */
/* Description:Close the opened file from OFS                        */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLFILE_OFSClose(_in_ OBJ_TAG objtag);

/*********************************************************************/
/* Function: DLFILE_OFSDelete                                        */
/*                                                                   */
/* Description:Deletes a file from OFS                               */
/*                                                                   */
/* Parameters: IN - File Name                                        */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLFILE_OFSDelete(_in_ const UBYTE *file_name);

/*********************************************************************/
/* Function: DLFILE_OFSOpenSync                                      */
/*                                                                   */
/* Description:Gets the data for the file scheme FILE                */
/*                                                                   */
/* Parameters: IN - file_name                                        */
/*             OUT - Object Tag                                      */
/*             IN_OUT - File size                                    */
/*             IN - file_open_mode: mode with which the file to be opened */
/*             OUT - data : pointer to the data                      */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLFILE_OFSOpenSync(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode, UBYTE **data);

DL_STATUS DLFILE_OFSOpenEx(_in_ UBYTE *file_name, _out_ OBJ_TAG *object_tag, OFSFNCLBK OFSSendClientEvent);

/*********************************************************************/
/* Function: DLFILE_OFSDirectoryAction                               */
/*                                                                   */
/* Description:This api is used to perform the following directory   */
/*               operations depending on the type of 'action' given  */
/*               as input.                                           */
/*                                                                   */
/* Parameters: IN - OFS_DIRECTORY_ACTION action:                     */
/*                          CREATE_DIRECTORY                         */
/*                          REMOVE_DIRECTORY                         */
/*                          RENAME_DIRECTORY                         */
/*                          CHANGE_DIRECTORY_MODE                    */
/*             IN - OFS_DIRECTORY_PARAMS dir_params :                */
/*                  Parameters for the directory given as input that */ 
/*                  aid in performing the action                     */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLFILE_OFSDirectoryAction(OFS_DIRECTORY_ACTION action, OFS_DIRECTORY_PARAMS dir_params);
#endif

