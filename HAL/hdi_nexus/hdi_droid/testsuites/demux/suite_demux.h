/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name      :   DROID
*  Task/Module Name  :   Demux
*  File Name         :   Suite_demux.h
*  Author            :   abhisgu6
*  Originated        :   18/05/2017
*
*  Description       :   function prototype and macros defined
*
*
**************************************************************************/

#ifndef SUITE_DEMUX_H
#define SUITE_DEMUX_H

#include "ucos.h"

#define DEMUX_TESTCASE_1  30201  /* Test case ID for Test case-1 */
#define DEMUX_TESTCASE_2  30202  /* Test case ID for Test case-2 */

STATUS TestSuite_Demux(ULONG testcase_id);
STATUS Demux_TestCase_1(ULONG testcase_id);
STATUS Demux_TestCase_2(ULONG testcase_id);

#endif /* SUITE_DEMUX_H */

