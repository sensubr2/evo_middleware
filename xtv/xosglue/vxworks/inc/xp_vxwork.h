
/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV Porting layer for VXWorks Header file

  ===========================================================================
  VSS file:    $Workfile: xp_vxwork.h $    $Revision: 2 $
  VSS last change:    $Author: Shrosenb $    $Date: 4/18/05 12:35p $    $Modtime: 4/18/05 12:35p $

\*****************************************************************************/

#define MAX_USER_PRIORITY        150
#define MIN_USER_PRIORITY        255

#ifndef H_XPORTVXWORKS
#define H_XPORTVXWORKS


/* Real Time kernel dependent include files */
#include <usrconfig.h>
/*#include "task.h"*/

#if defined FOXTEL_7401_IQ2_2SR || defined FOXTEL_7401_IQ2_4SR
/* Cq00014343: XOSGLUE needs to define 20KB Stack for all IQ2 component stacks */
#define MIN_STACK_SIZE	0x00005000u
#else
#define MIN_STACK_SIZE	0x00000010u
#endif

#define X_NDS_OS_PRIORITY_LEVEL_00         (MAX_USER_PRIORITY)
#define X_NDS_OS_PRIORITY_LEVEL_01         (MAX_USER_PRIORITY + 1)
#define X_NDS_OS_PRIORITY_LEVEL_02         (MAX_USER_PRIORITY + 2)
#define X_NDS_OS_PRIORITY_LEVEL_03         (MAX_USER_PRIORITY + 3)
#define X_NDS_OS_PRIORITY_LEVEL_04         (MAX_USER_PRIORITY + 4)
#define X_NDS_OS_PRIORITY_LEVEL_05         (MAX_USER_PRIORITY + 5)
#define X_NDS_OS_PRIORITY_LEVEL_06         (MAX_USER_PRIORITY + 6)
#define X_NDS_OS_PRIORITY_LEVEL_07         (MAX_USER_PRIORITY + 7)
#define X_NDS_OS_PRIORITY_LEVEL_08         (MAX_USER_PRIORITY + 8)
#define X_NDS_OS_PRIORITY_LEVEL_09         (MAX_USER_PRIORITY + 8)
#define X_NDS_OS_PRIORITY_LEVEL_10         (MAX_USER_PRIORITY + 8)  /* Harmonizer tasks + old version */
#define X_NDS_OS_PRIORITY_LEVEL_11         (MAX_USER_PRIORITY + 8)
#define X_NDS_OS_PRIORITY_LEVEL_12         (MAX_USER_PRIORITY + 8)
#define X_NDS_OS_PRIORITY_LEVEL_13         (MAX_USER_PRIORITY + 8)
#define X_NDS_OS_PRIORITY_LEVEL_14         (MAX_USER_PRIORITY + 8)
#define X_NDS_OS_PRIORITY_LEVEL_15         (MAX_USER_PRIORITY + 9)
#define X_NDS_OS_PRIORITY_LEVEL_16         (MAX_USER_PRIORITY + 9)
#define X_NDS_OS_PRIORITY_LEVEL_17         (MAX_USER_PRIORITY + 9)
#define X_NDS_OS_PRIORITY_LEVEL_18         (MAX_USER_PRIORITY + 9)
#define X_NDS_OS_PRIORITY_LEVEL_19         (MAX_USER_PRIORITY + 9)
#define X_NDS_OS_PRIORITY_LEVEL_20         (MAX_USER_PRIORITY + 10)
#define X_NDS_OS_PRIORITY_LEVEL_21         (MAX_USER_PRIORITY + 11)
#define X_NDS_OS_PRIORITY_LEVEL_22         (MAX_USER_PRIORITY + 11)
#define X_NDS_OS_PRIORITY_LEVEL_23         (MAX_USER_PRIORITY + 12)
#define X_NDS_OS_PRIORITY_LEVEL_24         (MAX_USER_PRIORITY + 12)
#define X_NDS_OS_PRIORITY_LEVEL_25         (MAX_USER_PRIORITY + 13)
#define X_NDS_OS_PRIORITY_LEVEL_26         (MAX_USER_PRIORITY + 13)
#define X_NDS_OS_PRIORITY_LEVEL_27         (MAX_USER_PRIORITY + 14)
#define X_NDS_OS_PRIORITY_LEVEL_28         (MAX_USER_PRIORITY + 14)
#define X_NDS_OS_PRIORITY_LEVEL_29         (MAX_USER_PRIORITY + 15)
#define X_NDS_OS_PRIORITY_LEVEL_30         (MAX_USER_PRIORITY + 15)
#define X_NDS_OS_PRIORITY_LEVEL_31         (MAX_USER_PRIORITY + 16)
#define X_NDS_OS_PRIORITY_LEVEL_32         (MAX_USER_PRIORITY + 16)
#define X_NDS_OS_PRIORITY_LEVEL_33         (MAX_USER_PRIORITY + 17)
#define X_NDS_OS_PRIORITY_LEVEL_34         (MAX_USER_PRIORITY + 17)
#define X_NDS_OS_PRIORITY_LEVEL_35         (MAX_USER_PRIORITY + 18)
#define X_NDS_OS_PRIORITY_LEVEL_36         (MAX_USER_PRIORITY + 18)
#define X_NDS_OS_PRIORITY_LEVEL_37         (MAX_USER_PRIORITY + 19)
#define X_NDS_OS_PRIORITY_LEVEL_38         (MAX_USER_PRIORITY + 19)
#define X_NDS_OS_PRIORITY_LEVEL_39         (MAX_USER_PRIORITY + 20)
#define X_NDS_OS_PRIORITY_LEVEL_40         (MAX_USER_PRIORITY + 20)
#define X_NDS_OS_PRIORITY_LEVEL_41         (MAX_USER_PRIORITY + 21)
#define X_NDS_OS_PRIORITY_LEVEL_42         (MAX_USER_PRIORITY + 21)
#define X_NDS_OS_PRIORITY_LEVEL_43         (MAX_USER_PRIORITY + 22)
#define X_NDS_OS_PRIORITY_LEVEL_44         (MAX_USER_PRIORITY + 22)
#define X_NDS_OS_PRIORITY_LEVEL_45         (MAX_USER_PRIORITY + 23)
#define X_NDS_OS_PRIORITY_LEVEL_46         (MAX_USER_PRIORITY + 23)
#define X_NDS_OS_PRIORITY_LEVEL_47         (MAX_USER_PRIORITY + 24)
#define X_NDS_OS_PRIORITY_LEVEL_48         (MAX_USER_PRIORITY + 24)
#define X_NDS_OS_PRIORITY_LEVEL_49         (MAX_USER_PRIORITY + 25)
#define X_NDS_OS_PRIORITY_LEVEL_50         (MAX_USER_PRIORITY + 25)
#define X_NDS_OS_PRIORITY_LEVEL_51         (MAX_USER_PRIORITY + 26)
#define X_NDS_OS_PRIORITY_LEVEL_52         (MAX_USER_PRIORITY + 26)
#define X_NDS_OS_PRIORITY_LEVEL_53         (MAX_USER_PRIORITY + 27)
#define X_NDS_OS_PRIORITY_LEVEL_54         (MAX_USER_PRIORITY + 27)
#define X_NDS_OS_PRIORITY_LEVEL_55         (MAX_USER_PRIORITY + 28)
#define X_NDS_OS_PRIORITY_LEVEL_56         (MAX_USER_PRIORITY + 28)
#define X_NDS_OS_PRIORITY_LEVEL_57         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_58         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_59         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_60         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_61         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_62         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_63         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_64         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_65         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_66         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_67         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_68         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_69         (MAX_USER_PRIORITY + 29)
#define X_NDS_OS_PRIORITY_LEVEL_70         (MAX_USER_PRIORITY + 30)  /* Harmonizer Parser task  */
#define X_NDS_OS_PRIORITY_LEVEL_71         (MAX_USER_PRIORITY + 31)  /* Harmonizer Receive task */
#define X_NDS_OS_PRIORITY_LEVEL_72         (MAX_USER_PRIORITY + 32)  /* Harmonizer Respond task */
#define X_NDS_OS_PRIORITY_LEVEL_73         (MAX_USER_PRIORITY + 33)  /* Harmonizer FS Tests task #1 */
#define X_NDS_OS_PRIORITY_LEVEL_74         (MAX_USER_PRIORITY + 34)  /* Harmonizer FS Tests task #2 */
#define X_NDS_OS_PRIORITY_LEVEL_75         (MAX_USER_PRIORITY + 35)  /* Harmonizer FS Tests task #3 */
#define X_NDS_OS_PRIORITY_LEVEL_76         (MAX_USER_PRIORITY + 36)
#define X_NDS_OS_PRIORITY_LEVEL_77         (MAX_USER_PRIORITY + 37)
#define X_NDS_OS_PRIORITY_LEVEL_78         (MAX_USER_PRIORITY + 38)
#define X_NDS_OS_PRIORITY_LEVEL_79         (MAX_USER_PRIORITY + 39)
#define X_NDS_OS_PRIORITY_LEVEL_80         (MAX_USER_PRIORITY + 40)  /* DB task */
#define X_NDS_OS_PRIORITY_LEVEL_81         (MAX_USER_PRIORITY + 41)  /* MLC/Bdom task */
#define X_NDS_OS_PRIORITY_LEVEL_82         (MAX_USER_PRIORITY + 42)  /* Series Engine task */
#define X_NDS_OS_PRIORITY_LEVEL_83         (MAX_USER_PRIORITY + 43)
#define X_NDS_OS_PRIORITY_LEVEL_84         (MAX_USER_PRIORITY + 44)
#define X_NDS_OS_PRIORITY_LEVEL_85         (MAX_USER_PRIORITY + 45)
/* MSCQ528735: XApp: duplicate priorities */
#define X_NDS_OS_PRIORITY_LEVEL_86         (MAX_USER_PRIORITY + 50)
#define X_NDS_OS_PRIORITY_LEVEL_87         (MAX_USER_PRIORITY + 51)
#define X_NDS_OS_PRIORITY_LEVEL_88         (MAX_USER_PRIORITY + 52)
#define X_NDS_OS_PRIORITY_LEVEL_89         (MAX_USER_PRIORITY + 53)
/* end of MSCQ528735: XApp: duplicate priorities */
#define X_NDS_OS_PRIORITY_LEVEL_90         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_91         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_92         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_93         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_94         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_95         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_96         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_97         (MAX_USER_PRIORITY + 46)
#define X_NDS_OS_PRIORITY_LEVEL_98         (MAX_USER_PRIORITY + 47) /* Housekeeping task */
#define X_NDS_OS_PRIORITY_LEVEL_99         (MAX_USER_PRIORITY + 105)  /* DBG task - VxWorks lowest priority possible*/
#define X_NDS_OS_PRIORITY_LEVEL_100			50 /* yes, the highest priority */
#define X_NDS_OS_PRIORITY_LEVEL_101   	   (MAX_USER_PRIORITY + 99)
/*******************************************************************/
/* System dependent definitions								       */
/*******************************************************************/

#define X_NDS_OS_TICKS_PER_SECOND   15625
#define X_NDS_MAX_TASK 32

#ifndef X_NDS_MAX_SEM
#define X_NDS_MAX_SEM 40
#endif /* X_NDS_MAX_SEM */

#define OS_CONSUME_STACK_SIZE	1024

#endif
