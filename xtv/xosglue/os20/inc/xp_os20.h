/********************************************************************
 * XP_OS20.H
 * ----------
 * Digital Verifier - OS/20 related definitions in portable format .
 *
 * (C)Copyright 1997 News Datacom Research Ltd - All Rights Reserved.
 *
 * Created by Leonid Sandler, July 1997
 * Modifed for XTV by David Salis, February 2003
 *******************************************************************/
#ifndef H_X_POS20
#define H_X_POS20


/* Real Time kernel dependent include files */
#include "interrup.h"
#include "kernel.h"
#include "message.h"
#include "ostime.h"
#include "partitio.h"
#include "semaphor.h"
#include "task.h"

 /* Priorites should be defined at the integration time;
    The higher number pefers to higher priority
  */
#define X_NDS_OS_PRIORITY_LEVEL_00         (MAX_USER_PRIORITY)  
#define X_NDS_OS_PRIORITY_LEVEL_01         (MAX_USER_PRIORITY)   
#define X_NDS_OS_PRIORITY_LEVEL_02         (MAX_USER_PRIORITY)      
#define X_NDS_OS_PRIORITY_LEVEL_03         (MAX_USER_PRIORITY)      
#define X_NDS_OS_PRIORITY_LEVEL_04         (MAX_USER_PRIORITY)  
#define X_NDS_OS_PRIORITY_LEVEL_05         (MAX_USER_PRIORITY - 1)   
#define X_NDS_OS_PRIORITY_LEVEL_06         (MAX_USER_PRIORITY - 1)  
#define X_NDS_OS_PRIORITY_LEVEL_07         (MAX_USER_PRIORITY - 1) 
#define X_NDS_OS_PRIORITY_LEVEL_08         (MAX_USER_PRIORITY - 1)  /* Metadata Verifier task */
#define X_NDS_OS_PRIORITY_LEVEL_09         (MAX_USER_PRIORITY - 1)  
#define X_NDS_OS_PRIORITY_LEVEL_10         (MAX_USER_PRIORITY - 2)  /* Harmonizer tasks - old version */    
#define X_NDS_OS_PRIORITY_LEVEL_11         (MAX_USER_PRIORITY - 2) 
#define X_NDS_OS_PRIORITY_LEVEL_12         (MAX_USER_PRIORITY - 2) 
#define X_NDS_OS_PRIORITY_LEVEL_13         (MAX_USER_PRIORITY - 2) 
#define X_NDS_OS_PRIORITY_LEVEL_14         (MAX_USER_PRIORITY - 2) 
#define X_NDS_OS_PRIORITY_LEVEL_15         (MAX_USER_PRIORITY - 3) /* Metadata Play task */     
#define X_NDS_OS_PRIORITY_LEVEL_16         (MAX_USER_PRIORITY - 3)      
#define X_NDS_OS_PRIORITY_LEVEL_17         (MAX_USER_PRIORITY - 3) 
#define X_NDS_OS_PRIORITY_LEVEL_18         (MAX_USER_PRIORITY - 3)  
#define X_NDS_OS_PRIORITY_LEVEL_19         (MAX_USER_PRIORITY - 3)  
#define X_NDS_OS_PRIORITY_LEVEL_20         (MAX_USER_PRIORITY - 3) /* Rasp High task */
#define X_NDS_OS_PRIORITY_LEVEL_21         (MAX_USER_PRIORITY - 4) 
#define X_NDS_OS_PRIORITY_LEVEL_22         (MAX_USER_PRIORITY - 4) 
#define X_NDS_OS_PRIORITY_LEVEL_23         (MAX_USER_PRIORITY - 4) 
#define X_NDS_OS_PRIORITY_LEVEL_24         (MAX_USER_PRIORITY - 4) 
#define X_NDS_OS_PRIORITY_LEVEL_25         (MAX_USER_PRIORITY - 4)      
#define X_NDS_OS_PRIORITY_LEVEL_26         (MAX_USER_PRIORITY - 4)      
#define X_NDS_OS_PRIORITY_LEVEL_27         (MAX_USER_PRIORITY - 5) 
#define X_NDS_OS_PRIORITY_LEVEL_28         (MAX_USER_PRIORITY - 5)  
#define X_NDS_OS_PRIORITY_LEVEL_29         (MAX_USER_PRIORITY - 5)  
#define X_NDS_OS_PRIORITY_LEVEL_30         (MAX_USER_PRIORITY - 5)
#define X_NDS_OS_PRIORITY_LEVEL_31         (MAX_USER_PRIORITY - 5) 
#define X_NDS_OS_PRIORITY_LEVEL_32         (MAX_USER_PRIORITY - 5) 
#define X_NDS_OS_PRIORITY_LEVEL_33         (MAX_USER_PRIORITY - 6) 
#define X_NDS_OS_PRIORITY_LEVEL_34         (MAX_USER_PRIORITY - 6) 
#define X_NDS_OS_PRIORITY_LEVEL_35         (MAX_USER_PRIORITY - 6)      
#define X_NDS_OS_PRIORITY_LEVEL_36         (MAX_USER_PRIORITY - 6)      
#define X_NDS_OS_PRIORITY_LEVEL_37         (MAX_USER_PRIORITY - 6) 
#define X_NDS_OS_PRIORITY_LEVEL_38         (MAX_USER_PRIORITY - 6)  
#define X_NDS_OS_PRIORITY_LEVEL_39         (MAX_USER_PRIORITY - 7)  
#define X_NDS_OS_PRIORITY_LEVEL_40         (MAX_USER_PRIORITY - 7)
#define X_NDS_OS_PRIORITY_LEVEL_41         (MAX_USER_PRIORITY - 7) 
#define X_NDS_OS_PRIORITY_LEVEL_42         (MAX_USER_PRIORITY - 7) 
#define X_NDS_OS_PRIORITY_LEVEL_43         (MAX_USER_PRIORITY - 7) 
#define X_NDS_OS_PRIORITY_LEVEL_44         (MAX_USER_PRIORITY - 7) 
#define X_NDS_OS_PRIORITY_LEVEL_45         (MAX_USER_PRIORITY - 8)      
#define X_NDS_OS_PRIORITY_LEVEL_46         (MAX_USER_PRIORITY - 8)      
#define X_NDS_OS_PRIORITY_LEVEL_47         (MAX_USER_PRIORITY - 8) 
#define X_NDS_OS_PRIORITY_LEVEL_48         (MAX_USER_PRIORITY - 8)  
#define X_NDS_OS_PRIORITY_LEVEL_49         (MAX_USER_PRIORITY - 8)  
#define X_NDS_OS_PRIORITY_LEVEL_50         (MAX_USER_PRIORITY - 8)
#define X_NDS_OS_PRIORITY_LEVEL_51         (MAX_USER_PRIORITY - 9) 
#define X_NDS_OS_PRIORITY_LEVEL_52         (MAX_USER_PRIORITY - 9) 
#define X_NDS_OS_PRIORITY_LEVEL_53         (MAX_USER_PRIORITY - 9) 
#define X_NDS_OS_PRIORITY_LEVEL_54         (MAX_USER_PRIORITY - 9) 
#define X_NDS_OS_PRIORITY_LEVEL_55         (MAX_USER_PRIORITY - 9)      
#define X_NDS_OS_PRIORITY_LEVEL_56         (MAX_USER_PRIORITY - 9)      
#define X_NDS_OS_PRIORITY_LEVEL_57         (MAX_USER_PRIORITY - 10) 
#define X_NDS_OS_PRIORITY_LEVEL_58         (MAX_USER_PRIORITY - 10)  
#define X_NDS_OS_PRIORITY_LEVEL_59         (MAX_USER_PRIORITY - 10)  
#define X_NDS_OS_PRIORITY_LEVEL_60         (MAX_USER_PRIORITY - 10)
#define X_NDS_OS_PRIORITY_LEVEL_61         (MAX_USER_PRIORITY - 10) 
#define X_NDS_OS_PRIORITY_LEVEL_62         (MAX_USER_PRIORITY - 10) 
#define X_NDS_OS_PRIORITY_LEVEL_63         (MAX_USER_PRIORITY - 11) 
#define X_NDS_OS_PRIORITY_LEVEL_64         (MAX_USER_PRIORITY - 11) 
#define X_NDS_OS_PRIORITY_LEVEL_65         (MAX_USER_PRIORITY - 11)      
#define X_NDS_OS_PRIORITY_LEVEL_66         (MAX_USER_PRIORITY - 11)      
#define X_NDS_OS_PRIORITY_LEVEL_67         (MAX_USER_PRIORITY - 11) 
#define X_NDS_OS_PRIORITY_LEVEL_68         (MAX_USER_PRIORITY - 11)  
#define X_NDS_OS_PRIORITY_LEVEL_69         (MAX_USER_PRIORITY - 12)  
#define X_NDS_OS_PRIORITY_LEVEL_70         (MAX_USER_PRIORITY - 12)  /* Harmonizer Parser task  */
#define X_NDS_OS_PRIORITY_LEVEL_71         (MAX_USER_PRIORITY - 12)  /* Harmonizer Receive task */
#define X_NDS_OS_PRIORITY_LEVEL_72         (MAX_USER_PRIORITY - 12)  /* Harmonizer Respond task */
#define X_NDS_OS_PRIORITY_LEVEL_73         (MAX_USER_PRIORITY - 12)  /* Harmonizer FS Tests task #1 */   
#define X_NDS_OS_PRIORITY_LEVEL_74         (MAX_USER_PRIORITY - 12)  /* Harmonizer FS Tests task #2 */
#define X_NDS_OS_PRIORITY_LEVEL_75         (MAX_USER_PRIORITY - 12)  /* Harmonizer FS Tests task #3 */
#define X_NDS_OS_PRIORITY_LEVEL_76         (MAX_USER_PRIORITY - 12)  
#define X_NDS_OS_PRIORITY_LEVEL_77         (MAX_USER_PRIORITY - 12) 
#define X_NDS_OS_PRIORITY_LEVEL_78         (MAX_USER_PRIORITY - 13)  
#define X_NDS_OS_PRIORITY_LEVEL_79         (MAX_USER_PRIORITY - 13)  
#define X_NDS_OS_PRIORITY_LEVEL_80         (MAX_USER_PRIORITY - 13)  /* DB task */
#define X_NDS_OS_PRIORITY_LEVEL_81         (MAX_USER_PRIORITY - 13)  /* MLC/Bdom task */
#define X_NDS_OS_PRIORITY_LEVEL_82         (MAX_USER_PRIORITY - 13)  /* Series Engine task */
#define X_NDS_OS_PRIORITY_LEVEL_83         (MAX_USER_PRIORITY - 13) 
#define X_NDS_OS_PRIORITY_LEVEL_84         (MAX_USER_PRIORITY - 13) 
#define X_NDS_OS_PRIORITY_LEVEL_85         (MAX_USER_PRIORITY - 13)  
#define X_NDS_OS_PRIORITY_LEVEL_86         (MAX_USER_PRIORITY - 13)      
#define X_NDS_OS_PRIORITY_LEVEL_87         (MAX_USER_PRIORITY - 13)   
#define X_NDS_OS_PRIORITY_LEVEL_88         (MAX_USER_PRIORITY - 13)   
#define X_NDS_OS_PRIORITY_LEVEL_89         (MAX_USER_PRIORITY - 13)  
#define X_NDS_OS_PRIORITY_LEVEL_90         (MAX_USER_PRIORITY - 13)  
#define X_NDS_OS_PRIORITY_LEVEL_91         (MAX_USER_PRIORITY - 13)  
#define X_NDS_OS_PRIORITY_LEVEL_92         (MAX_USER_PRIORITY - 13)   
#define X_NDS_OS_PRIORITY_LEVEL_93         (MAX_USER_PRIORITY - 13)   
#define X_NDS_OS_PRIORITY_LEVEL_94         (MAX_USER_PRIORITY - 13)  
#define X_NDS_OS_PRIORITY_LEVEL_95         (MAX_USER_PRIORITY - 13)     
#define X_NDS_OS_PRIORITY_LEVEL_96         (MAX_USER_PRIORITY - 13)       
#define X_NDS_OS_PRIORITY_LEVEL_97         (MAX_USER_PRIORITY - 13) 
#define X_NDS_OS_PRIORITY_LEVEL_98         (MAX_USER_PRIORITY - 13)  /* Housekeeping task */
#define X_NDS_OS_PRIORITY_LEVEL_99         (MAX_USER_PRIORITY - 13)  /* Watchdog task */
/*******************************************************************/
/* System dependent definitions								       */
/*******************************************************************/

#define X_NDS_OS_TICKS_PER_SECOND   15625
#define X_NDS_MAX_TASK 16
#define OS_CONSUME_STACK_SIZE		1024

#endif            /* H_X_POS20 */
