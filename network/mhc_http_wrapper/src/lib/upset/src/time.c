/*
 * Copyright (c) NDS Limited 2010
 *
 * PROPRIETARY & CONFIDENTIAL
 * 
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/* 
** Component	   : HTTP
** Interface	   : time.c
** Creation		   : 17 March 2010
** Author  		   : Sylvain MARTIENNE
** Description  : time management
*/

#include <stdint.h>
#include <sys/types.h>

#include <upset/time_int.h>

#include <systemtime.h>


time_t NDS_time(time_t *t)
{
  SYSTEMTIME_TIMEDATE systemtime;

  if (SYSTEMTIME_GetTime(&systemtime) != SYSTEMTIME_STATUS_OK)
    {
      return((time_t)-1);
    }
    
  if (t)
    {
      *t = (time_t)systemtime;
    }
  
  return((time_t)systemtime);
}

