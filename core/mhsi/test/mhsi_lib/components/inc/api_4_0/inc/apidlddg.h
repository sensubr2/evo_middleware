/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Phase 1 API
*  Task/Module Name    :  Download
*  File Name           :  apidlddg.h
*  Author              :  Martin Finn
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   TAYLORST  $$Date:   May 19 2000 09:10:32  $
*
******************************************************************************/

#ifndef _APIDLDDG_H
#define _APIDLDDG_H

/*! \file apidlddg.h
 *
 *  \brief API for Download Diagnostic.
 */

/**************
 *  Defines   *
 **************/

#ifndef CLOCKS_PER_SEC
#include <time.h>
#endif /* #ifndef CLOCKS_PER_SEC */

#ifdef STBS
#include "extime.h"
#endif
/*! \ingroup apidlddg_defines
 * @{
 */

#define DLD_MAX_ERR_COMMENT           (30)
								/*!< Max length of DLD_ERROR comment */
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apidlddg_enum
 * @{
 */

/*! \brief    Current Status of Download Diagnostic */
typedef enum dld_current_status {
        DLD_IDLE,
        DLD_RUNNING,
        DLD_ABORTED,
        DLD_WAIT_USER,
        DLD_WAIT_SERVICE,
        DLD_WAIT_SECTION,
        DLD_FINISHED
} DLD_CURRENT_STATUS;

/*! \brief   Error level of Download Diagnostic */
typedef enum dld_error_level {
        DLD_UNRECOVERABLE_ERROR,
        DLD_RECOVERABLE_ERROR,
        DLD_NO_ERROR_LEVEL
} DLD_ERROR_LEVEL;

/*! \brief  Type of Download Diagnostic error */
typedef enum dld_error_type {
        DLD_GENERAL_ERROR,
        DLD_SECTION_ERROR,
        DLD_PMT_ERROR,
        DLD_CDS_ERROR,
        DLD_NO_ERROR_TYPE
} DLD_ERROR_TYPE;

/*! \brief   Different errors of Download Diagnostic: general,section,pmt,and cds errors */
typedef enum dld_error_number {
        DLD_NO_ERROR,

        /* general errors */
        DLD_CODE_VERIFICATION_FAILURE,
        DLD_PROGRAM_FLASH_FAILURE,
        DLD_UNEXPECTED_OS_MESSAGE,
        DLD_UNEXPECTED_RETURN,
        DLD_UNEXPECTED_EVENT,
        DLD_TIMER_NOT_AVAILABLE,
        DLD_TIMED_OUT,
        DLD_SWITCH_NO_VERSION,
        DLD_ALREADY_IN_FLASH,
        DLD_NO_INACTIVE_CODE,

        /* section errors */
        DLD_CANNOT_LOCK_SECTION,
        DLD_DESC_NOT_FOUND,
        DLD_INVALID_HEADER,
        DLD_SECTION_UNAVAILABLE,

        /* pmt errors */
        DLD_CODE_STREAM_NOT_FOUND,
        DLD_NOT_IN_SERVICE,

        /* cds errors */
        DLD_CDS_INVALID_CDS,
        DLD_INCORRECT_DLD_RECEIVED,
        DLD_SOFTWARE_SIZE_INVALID,
        DLD_SW_DESC_INCONSISTENT,
        DLD_CDB_SECTION_NOT_FOUND,
        DLD_INVALID_SIGNATURE,

        /* end of error numbers */
        DLD_NO_ERROR_NUMBER
} DLD_ERROR_NUMBER;

/*! \brief   Parameters of Download Diagnostic error  */
typedef struct dld_error {
        DLD_ERROR_LEVEL         error_level;
        DLD_ERROR_TYPE          error_type;
        DLD_ERROR_NUMBER        error_number;
        char                    error_comment[DLD_MAX_ERR_COMMENT+1];
                                                    /* +1 for null terminator */
        UBYTE                   error_count;
} DLD_ERROR;

/*! \brief  Parameters of  Download Diagnostic */
typedef struct dld_diagnostic
{
        DLD_CURRENT_STATUS      current_status;
        DLD_ERROR               last_dld_error;
        struct tm               start_time;
        struct tm               end_time;
        UBYTE                   percentage_dld;
} DLD_DIAGNOSTIC;
/*! @} */


/*! \ingroup apidlddg_defines
 * @{
 */
#define DLD_DIAGNOSTICS_NOT_AVAILABLE (0x58f0)
							/*!< Download diagnostics not available */
/*! @} */

/**************
 *    Functions     *
 **************/

/*! \ingroup apidlddg_functions
 * @{
 */
/****************************************************************************
 *
 *  Function Name : APIGetDownloadDiagnostic
 *
 ******************************************************************************/
/*!
 *  \brief       		 Get a 'snapshot' of the current download diagnostics information.
 *
 *  \param[out]        *dld_diagnostic     Pointer containing the download diagnostics information.
 *
 *  \pre                 Diagnostics have been initialised
 *  \post                Snapshot of current download diagnostics returned
 *
 *  \return             STATUS
 * 			       OK 				if diagnostics were available
 *                 		DLD_DIAGNOSTICS_UNAVAILABLE         otherwise
 *
 ******************************************************************************/
extern STATUS APIGetDownloadDiagnostic(DLD_DIAGNOSTIC *dld_diagnostic);
/*! @} */

/****************************************************************************
 *
 *  Function Name : APIGetBL2DownloadDiagnostic
 *
 ******************************************************************************/
/*!
 *  \brief       		 Get a 'snapshot' of the BL2 download diagnostics information.
 *
 *  \param[out]        *dld_diagnostic     Pointer containing the download diagnostics information.
 *
 *  \pre                 Diagnostics have been initialised
 *  \post                Snapshot of current download diagnostics returned
 *
 *  \return             STATUS
 * 			       OK 				if diagnostics were available
 *                 		DLD_DIAGNOSTICS_UNAVAILABLE         otherwise
 *
 ******************************************************************************/

extern STATUS APIGetBL2DownloadDiagnostic(DLD_DIAGNOSTIC *dld_diagnostic);

#endif /* #ifndef _APIDLDDG_H */
