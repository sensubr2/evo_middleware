/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 *******************************************************************************/

/*! \file lps_debug.h
 *  \brief lps debug declaration.
 *
 *  Internal function for LPS debug control
 *
 *  \author
 *
 */

#ifndef _LPS_DEBUG_H_
#define _LPS_DEBUG_H_

/*******************************************************************************
 *                               Includes                                       *
 *******************************************************************************/


/*******************************************************************************
 *                               Defines                                       *
 *******************************************************************************/
#if (defined _DEBUG && defined ENABLE_LPS_ENTRY_EXIT_DBG)
#define LPS_FUNC_ENTRY(X) LPS_DBG(X)
#define LPS_FUNC_EXIT(X) LPS_DBG(X)
#else
#define LPS_FUNC_ENTRY(X)
#define LPS_FUNC_EXIT(X)
#endif

#define LPS_MSG(X) LPS_DBG(X)
#define LPS_ERR(X) LPS_DBG(X)

/**
 * This printf is added for QC to identify geniune booking failures,
 * or failure because of something not realized yet through EMD.
 * It will be removed once all booking related feaures supported via EMD.
 */
#define LPS_FATAL_UNSUPPORTED(X) printf("%s %d >>", INS_FILE_LINE); printf X; printf("\n")

/*******************************************************************************
 *                            Typedefs                                         *
 ***************************************************************************** */

/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

 /*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ***************************************************************************** */

#endif /*_LPS_DEBUG_H_ */

