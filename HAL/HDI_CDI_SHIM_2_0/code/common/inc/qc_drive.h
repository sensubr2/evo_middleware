/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QC Tools
*  Task/Module Name    :  QC Tools
*  File Name           :  qc_drive.h
*  Author              :  K. Weatherhead
*  Originated          :  17/4/97
*
*  Description         :  Drivers to QC Tools Interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:14:00  $
*
******************************************************************************/

#ifndef _QC_DRIVE_H
#define _QC_DRIVE_H

/* Lengths provided for information only DO NOT CHANGE */
#define MAX_OUTPUT_LINE_LENGTH      300
#define OUTPUT_LINE_BUFFER_SIZE     (MAX_OUTPUT_LINE_LENGTH+2)

#define CTRL_TRACE_ON               0x00000000
#define CTRL_TRACE_OFF              0x00000001

/* functions to be defined in drivers for call by QC Tools */

extern ULONG QCHDIGetTimestamp(void);

extern void QCHDITraceOutput( const char *text );
extern ULONG QCHDIGetTraceCtrlFlags(void);

/* functions defined in QC Tools to be called by drivers */

/* none */

#endif /*_QC_DRIVE_H*/
