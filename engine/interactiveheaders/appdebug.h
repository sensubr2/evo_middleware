/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name         :  AppEngine										  *
*  Task/Module Name     :  Engine Debug Macros                                *
*  File Name            :  Elog.h											  *
*  Author               :  PramodK											  *
*  Originated           :  Oct 14 2008                                        *
*                                                                             *
*  Description          :  Interface to define macros for logging             *
*                       :                                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:		  $$Author:   		 $$Date:							  *
*                                                                             *
******************************************************************************/

/*Defines for the logs*/
#define     MAX_FILE_NAME_SIZE  (32)
#define     MAX_FUNC_NAME_SIZE  (64)
#define     MAX_DEBUG_MSG_SIZE  (256)

/*********************************************************************/
/* Function: APPMGRAPIDebug                                */
/*                                                                   */
/* Description:   Prints the debug logs onto RS232 or HDD                                                   */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
void 
	APPMGRAPIDebug(UBYTE compId, UBYTE *filename, UBYTE *functionname, ULONG line, USHORT severity,  const char *format, ...);
	

/*********************************************************************/
/* Function: APPMGRRegisterCompXDebug                                */
/*                                                                   */
/* Description:  Registers the component name with XDebug module     */
/*		and returns the component id                                 */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
STATUS 
	APPDebugRegisterCompXDebug(const char* compName, UBYTE *compId);

/*********************************************************************/
/* Function: EngineDebugHeader		                                 */
/*                                                                   */
/* Description:  Creates the Debug Header							 */
/*										                             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
void 
    EngineDebugHeader (ULONG  type, const UBYTE comp_id, const char* fileName, const char* funcName,ULONG nLine);

/*********************************************************************/
/* Function: EngineDebug									         */
/*                                                                   */
/* Description:  Prints the Debug message along with header created  */
/*										                             */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS            :                                            */
/*                      :                                            */
/* Parameters:                                                       */
/*********************************************************************/
void
   EngineDebug (const char *msg, ...);


