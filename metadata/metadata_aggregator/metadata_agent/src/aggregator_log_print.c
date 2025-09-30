/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include <stdio.h>
#include "aggregator_log_print.h"
#include "aggregator_debug.h"

int aggregatorMgrPrintMsg(char *msg)
{
#ifdef WIN32_OLD
    printf("Info Message = %s \n",msg);
#else
    MAG_DECLARE_FN();
    MAG_LOG_INFO(("Info message = %s",	msg));
#endif
    return 0;
}

int aggregatorMgrPrintError(char * error_msg)
{
#ifdef WIN32_OLD
    printf("Error Message = %s \n",error_msg);
#else
    MAG_DECLARE_FN();
    MAG_LOG_ERROR(("Error_msg = %s",error_msg));
#endif
    return 0;
}


