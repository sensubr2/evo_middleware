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
*  File Name           :  owrfile.h                                           *
*  Author              :  Smitha B S                                                  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  FFS/BFS via OFS                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:             $$Date:   jul 22 2019 13:00:00  $ *
*                                                                             *
******************************************************************************/

#ifndef _OWR_FILE_H_
#define _OWR_FILE_H_

/* Core Includes */
#include "apiofs.h"

/*----------------------- Defines --------------------------*/

/*----------------------- Enumerations --------------------------*/

/*----------------------- Structures --------------------------*/

/*----------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: OWRFILE_OFSOpenSync                                          */
/*                                                                   */
/* Description:open a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - File Name                                        */
/*             OUT - Object Tag                                      */
/*             IN,OUT - File Size                                    */
/*             IN - TRUE:Read Mode FALSE: Write Mode                 */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS OWRFILE_OFSOpenSync(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode, _in_out_ UBYTE **data);
/*********************************************************************/
/* Function: OWRFILE_OFSOpen                                          */
/*                                                                   */
/* Description:open a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - File Name                                        */
/*             OUT - Object Tag                                      */
/*             IN,OUT - File Size                                    */
/*             IN - TRUE:Read Mode FALSE: Write Mode                 */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS OWRFILE_OFSOpen(_in_ const UBYTE *file_path, _out_ OBJ_TAG *objtag,
                            _in_out_ ULONG *file_size, _in_ UBYTE* file_open_mode);

/*********************************************************************/
/* Function: OWRFILE_OFSRead                                          */
/*                                                                   */
/* Description:Read a file from OFS                                  */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*             OUT - Pointer to file data                            */
/*             IN,OUT - File Size                                    */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS OWRFILE_OFSRead(_in_ OBJ_TAG objtag, _out_ UBYTE *file_data, _in_out_ ULONG *file_size);

/*********************************************************************/
/* Function: OWRFILE_OFSClose                                         */
/*                                                                   */
/* Description:Close the opened file from OFS                        */
/*                                                                   */
/* Parameters: IN - Object Tag                                       */
/*                                                                   */
/* Returns: OK - Sucess                                           */
/*          ERROR - Failure                                       */
/*********************************************************************/
STATUS OWRFILE_OFSClose(_in_ OBJ_TAG objtag);

#endif

