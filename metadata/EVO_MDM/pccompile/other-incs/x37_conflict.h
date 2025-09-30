/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Old conflict API part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_CONFLICT_H_
#define _X37_CONFLICT_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_common.h"   /* component ids to be used in error codes generation */
#include "x37_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */

	/* Obsolete conflict notifications */
	/* conflict notifications */
#define    E_XCONFLICT_NOTIFY_OCCURRED  (350)        /*!< @brief A conflict has occurred for a program.
											    @id Program ID of the conflicting program
											    @payload unsigned_short_val[0] : conflict type, one of the #XCONFLICT_TYPE values.
											   	@group #F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED   */
#define    E_XCONFLICT_NOTIFY_RESOLVED (351)      /*!< @brief A conflict has been resolved for a program (not implemented for this phase)
											    @id Program ID of the conflicting program
											    @payload unsigned_short_val[0] : conflict type, one of the #XCONFLICT_TYPE values.
											   	@group #F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED   */


/* @} */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** @addtogroup x37_conflict */
/* @{ */

/* old XCONFLICT definitions section */

typedef void	*XCONHANDLE; /*!< @brief Conflict object handle */

#define XCONHANDLE_ILLEGAL       ((XCONHANDLE) 0) /*!< @brief Illegal conflict handle value */

#define _XCONFLICT_MODULE  (18) /*!< @brief Old conflict module. */

/* XCONFLICT error codes */
#define XCONFLICT_WARN_INVALID_HANDLE  X_WARN_CREATE(_XCONFLICT_MODULE,XSTATUS_INVALID_HANDLE,"")  /*!< @brief Conflict module
                                                                                                            accessed with invalid handle. */


/** @brief conflict types */
/* If this enum has changed please correct type2str.c file */
typedef enum XCONFLICT_TYPE_ {
	E_XCONFLICT_TYPE_UNDEF = 0,

    E_XCONFLICT_TYPE_TUNER_IMMEDIATE, /*!< @brief Current tuner conflict */
    E_XCONFLICT_TYPE_TUNER_BOOKING, /*!< @brief Predicted tuner conflict between booked programs*/
    E_XCONFLICT_TYPE_DISK_IMMEDIATE, /*!< @brief Current disk conflict */
    E_XCONFLICT_TYPE_DISK_BOOKING, /*!< @brief Predicted disk conflict for booked programs*/

    E_XCONFLICT_TYPE_TUNER_BOOKING_HIGHER_PRIORITY, /*!< @brief Prediction whether a program will
													be recorded (i.e. whether the program will survive when a conflict
													exists); the program may not be fully recorded due to other programs of higher priority that would occupy the tuner. */

    E_XCONFLICT_TYPE_LAST    /* dummy - last enum value */
} XCONFLICT_TYPE;

/* @} */

/*****************************************************************************/
/* XCONFLICT functions - replaced by the RCM functions */
                                                                                                            /* \XRPC_OFF */

/*********************************************************************/
/** @addtogroup x37_conflict */
/* @{ */

/*===========================================================================*/
/** @brief Checks if a conflict of the specified type exists for the program ID.
    @param[in] prog_id       The program ID that poses a conflict.
    @param[in] type     Specifies the type of conflict to check
    @param[out] pExists Whether the conflict exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_Check(
            _in_  XPROGRAM_ID prog_id ,
            _in_  XCONFLICT_TYPE type ,
            _out_ XBOOL       *pExists                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a conflict resolution session.
    @param[out] pConHandle A handle to the conflict object.
    @param[in] prog_id   The program ID that poses a conflict.
    @param[in] type        Specifies the type of conflict involved
    @param[in] sort        Specifies the sort order of the programs in the conflict catalog
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCONFLICT_Close()
*/
PUBFUNC XSTATUS XCONFLICT_Open(_out_ XCONHANDLE  *pConHandle                   /* \XRPC OUT */,
            _in_ XPROGRAM_ID   prog_id,
            _in_ XCONFLICT_TYPE   type,
            _in_ XSORT_FUNC_TYPE sort);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a conflict resolution session and frees
                its allocated resources.
    @param[in] conHandle A handle to the conflict object.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCONFLICT_Open()
*/
PUBFUNC XSTATUS XCONFLICT_Close(_in_ XCONHANDLE conHandle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns whether an open conflict has been resolved.
    @param[in] conHandle          A handle to the conflict object.
    @param[out] pConflictResolved has the conflict been resolved or not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_IsResolved(_in_ XCONHANDLE conHandle,
                                     _out_ XBOOL *pConflictResolved                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the catalog of programs that conflicts with the program that initiated the conflict.
    @param[in] conHandle        A handle to the conflict object.  {HANDLE}
    @param[out] pCatHandle	   	 Catalog of the conflicting programs
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_GetCatalog(_in_ XCONHANDLE conHandle,
                                     _out_ void **pCatHandle                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the program that initiated the conflict.
    @param[in] conHandle        A handle to the conflict object.  {HANDLE}
    @param[out] pProg_id	   	 The program that initiated the conflict
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_GetProgramId (_in_ XCONHANDLE conHandle,
                                        _out_ XPROGRAM_ID *pProg_id                    /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */
  /* \XRPC_ON */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_CONFLICT_H_ */

