#ifndef MHW_NETFRONT_P_H_
#define MHW_NETFRONT_P_H_

/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


/******************************************************************************\
\******************************************************************************/
/*!
 * \file       NetFrontP.h
 * \brief      TBD
 *
 * \copydoc    NetFrontP
 * \addtogroup NetFrontP   NetFront Includes
 * \ingroup    NetFront
 *
 * \brief      TBD
 *
 *
 *    TBD
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/



#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include <slim/libcore.h>
#include <slim/libinet.h>
#include <slim/basis/clib.h>
#include <slim/basis/peer.h>
#include <slim/private/basis/base.h>
#include <slim/config/config.h>
#include <slim/private/libwww.h>
#include <slim/libwww.h>
#include <slim/libnf.h>


#define NETFRONT_SUCCESS         0
#define NETFRONT_ERROR           1
#define NETFRONT_E_BAD_ARGUMENT  2
#define NETFRONT_E_MEMORY        3
#define NETFRONT_E_NOT_FOUND     4
#define NETFRONT_E_NOT_IMPL      5
#define NETFRONT_E_EBL           6
#define NETFRONT_E_MHW           7


#define NETFRONT_MAX_STR_LEN     256
#define NETFRONT_MAX_FONTS_LEN   8

/* BGD For now let us comment out all the traces, Empty shells as of now  */

   #define NETFRONT_TRACE_FUNCTION_NAME(aFunctionName)
   #define NETFRONT_TRACE_ENTER(aFunctionName, aLevel, aParam)
   #define NETFRONT_TRACE_EXIT(aFunctionName, aLevel, aParam)
   #define NETFRONT_TRACE(aLevel, aParam)
   #define NETFRONT_NYI  NETFRONT_TRACE(0,("not yet implemented"))
/* BGD */

#define MHW_Error int
#define ERR_NONE 0

#endif /*MHW_NETFRONT_P_H_*/


/*! @} *//* end of NetFrontP */
