/********************************************************************
 * X_CNXT_KAL.H
 * ----------
 * Digital Verifier - Conexant related definitions in portable format
 *
 * (C)Copyright 1997 NDS plc - All Rights Reserved.
 *
 * Created by Aharon Rozenhauz, July 2005
 * Modifed for XTV by Danny Shavit, November 2005
*******************************************************************/
#ifndef H_X_CNXT_KAL
#define H_X_CNXT_KAL


/* Real Time kernel dependent include files */
#include "kal.h"

#define X_MAX_USER_PRIORITY        (CNXT_KAL_MAX_THREAD_PRIORITY - 16) /* saved for verifier */
#define X_MIN_USER_PRIORITY		1


#define X_NDS_OS_PRIORITY_LEVEL_00         (X_MAX_USER_PRIORITY)  
#define X_NDS_OS_PRIORITY_LEVEL_01         (X_MAX_USER_PRIORITY - 1)   
#define X_NDS_OS_PRIORITY_LEVEL_02         (X_MAX_USER_PRIORITY - 2)      
#define X_NDS_OS_PRIORITY_LEVEL_03         (X_MAX_USER_PRIORITY - 3)      
#define X_NDS_OS_PRIORITY_LEVEL_04         (X_MAX_USER_PRIORITY - 4)  
#define X_NDS_OS_PRIORITY_LEVEL_05         (X_MAX_USER_PRIORITY - 5)   
#define X_NDS_OS_PRIORITY_LEVEL_06         (X_MAX_USER_PRIORITY - 6)  
#define X_NDS_OS_PRIORITY_LEVEL_07         (X_MAX_USER_PRIORITY - 7) 
#define X_NDS_OS_PRIORITY_LEVEL_08         (X_MAX_USER_PRIORITY - 8)  /* Metadata Verifier task */ 
#define X_NDS_OS_PRIORITY_LEVEL_09         (X_MAX_USER_PRIORITY - 8)  
#define X_NDS_OS_PRIORITY_LEVEL_10         (X_MAX_USER_PRIORITY - 8)  /* Harmonizer tasks - old version */    
#define X_NDS_OS_PRIORITY_LEVEL_11         (X_MAX_USER_PRIORITY - 8) 
#define X_NDS_OS_PRIORITY_LEVEL_12         (X_MAX_USER_PRIORITY - 8) 
#define X_NDS_OS_PRIORITY_LEVEL_13         (X_MAX_USER_PRIORITY - 8) 
#define X_NDS_OS_PRIORITY_LEVEL_14         (X_MAX_USER_PRIORITY - 8) 
#define X_NDS_OS_PRIORITY_LEVEL_15         (X_MAX_USER_PRIORITY - 9)  /* Metadata Play task */    
#define X_NDS_OS_PRIORITY_LEVEL_16         (X_MAX_USER_PRIORITY - 9)      
#define X_NDS_OS_PRIORITY_LEVEL_17         (X_MAX_USER_PRIORITY - 9) 
#define X_NDS_OS_PRIORITY_LEVEL_18         (X_MAX_USER_PRIORITY - 9)  
#define X_NDS_OS_PRIORITY_LEVEL_19         (X_MAX_USER_PRIORITY - 9)  
#define X_NDS_OS_PRIORITY_LEVEL_20         (X_MAX_USER_PRIORITY - 10) /* Rasp High task */
#define X_NDS_OS_PRIORITY_LEVEL_21         (X_MAX_USER_PRIORITY - 11)
#define X_NDS_OS_PRIORITY_LEVEL_22         (X_MAX_USER_PRIORITY - 11)
#define X_NDS_OS_PRIORITY_LEVEL_23         (X_MAX_USER_PRIORITY - 12) 
#define X_NDS_OS_PRIORITY_LEVEL_24         (X_MAX_USER_PRIORITY - 12) 
#define X_NDS_OS_PRIORITY_LEVEL_25         (X_MAX_USER_PRIORITY - 13)      
#define X_NDS_OS_PRIORITY_LEVEL_26         (X_MAX_USER_PRIORITY - 13)       
#define X_NDS_OS_PRIORITY_LEVEL_27         (X_MAX_USER_PRIORITY - 14) 
#define X_NDS_OS_PRIORITY_LEVEL_28         (X_MAX_USER_PRIORITY - 14)  
#define X_NDS_OS_PRIORITY_LEVEL_29         (X_MAX_USER_PRIORITY - 15)  
#define X_NDS_OS_PRIORITY_LEVEL_30         (X_MAX_USER_PRIORITY - 15)
#define X_NDS_OS_PRIORITY_LEVEL_31         (X_MAX_USER_PRIORITY - 16) 
#define X_NDS_OS_PRIORITY_LEVEL_32         (X_MAX_USER_PRIORITY - 16) 
#define X_NDS_OS_PRIORITY_LEVEL_33         (X_MAX_USER_PRIORITY - 17) 
#define X_NDS_OS_PRIORITY_LEVEL_34         (X_MAX_USER_PRIORITY - 17) 
#define X_NDS_OS_PRIORITY_LEVEL_35         (X_MAX_USER_PRIORITY - 18)     
#define X_NDS_OS_PRIORITY_LEVEL_36         (X_MAX_USER_PRIORITY - 18)      
#define X_NDS_OS_PRIORITY_LEVEL_37         (X_MAX_USER_PRIORITY - 19) 
#define X_NDS_OS_PRIORITY_LEVEL_38         (X_MAX_USER_PRIORITY - 19) 
#define X_NDS_OS_PRIORITY_LEVEL_39         (X_MAX_USER_PRIORITY - 20)  
#define X_NDS_OS_PRIORITY_LEVEL_40         (X_MAX_USER_PRIORITY - 20)
#define X_NDS_OS_PRIORITY_LEVEL_41         (X_MAX_USER_PRIORITY - 21) 
#define X_NDS_OS_PRIORITY_LEVEL_42         (X_MAX_USER_PRIORITY - 21) 
#define X_NDS_OS_PRIORITY_LEVEL_43         (X_MAX_USER_PRIORITY - 22)
#define X_NDS_OS_PRIORITY_LEVEL_44         (X_MAX_USER_PRIORITY - 22)
#define X_NDS_OS_PRIORITY_LEVEL_45         (X_MAX_USER_PRIORITY - 23)      
#define X_NDS_OS_PRIORITY_LEVEL_46         (X_MAX_USER_PRIORITY - 23)      
#define X_NDS_OS_PRIORITY_LEVEL_47         (X_MAX_USER_PRIORITY - 24) 
#define X_NDS_OS_PRIORITY_LEVEL_48         (X_MAX_USER_PRIORITY - 24)  
#define X_NDS_OS_PRIORITY_LEVEL_49         (X_MAX_USER_PRIORITY - 25)  
#define X_NDS_OS_PRIORITY_LEVEL_50         (X_MAX_USER_PRIORITY - 25)
#define X_NDS_OS_PRIORITY_LEVEL_51         (X_MAX_USER_PRIORITY - 26) 
#define X_NDS_OS_PRIORITY_LEVEL_52         (X_MAX_USER_PRIORITY - 26) 
#define X_NDS_OS_PRIORITY_LEVEL_53         (X_MAX_USER_PRIORITY - 27) 
#define X_NDS_OS_PRIORITY_LEVEL_54         (X_MAX_USER_PRIORITY - 27) 
#define X_NDS_OS_PRIORITY_LEVEL_55         (X_MAX_USER_PRIORITY - 28)      
#define X_NDS_OS_PRIORITY_LEVEL_56         (X_MAX_USER_PRIORITY - 28)     
#define X_NDS_OS_PRIORITY_LEVEL_57         (X_MAX_USER_PRIORITY - 29) 
#define X_NDS_OS_PRIORITY_LEVEL_58         (X_MAX_USER_PRIORITY - 29)  
#define X_NDS_OS_PRIORITY_LEVEL_59         (X_MAX_USER_PRIORITY - 29)  
#define X_NDS_OS_PRIORITY_LEVEL_60         (X_MAX_USER_PRIORITY - 29)
#define X_NDS_OS_PRIORITY_LEVEL_61         (X_MAX_USER_PRIORITY - 29) 
#define X_NDS_OS_PRIORITY_LEVEL_62         (X_MAX_USER_PRIORITY - 29) 
#define X_NDS_OS_PRIORITY_LEVEL_63         (X_MAX_USER_PRIORITY - 29) 
#define X_NDS_OS_PRIORITY_LEVEL_64         (X_MAX_USER_PRIORITY - 29) 
#define X_NDS_OS_PRIORITY_LEVEL_65         (X_MAX_USER_PRIORITY - 29)      
#define X_NDS_OS_PRIORITY_LEVEL_66         (X_MAX_USER_PRIORITY - 29)      
#define X_NDS_OS_PRIORITY_LEVEL_67         (X_MAX_USER_PRIORITY - 29) 
#define X_NDS_OS_PRIORITY_LEVEL_68         (X_MAX_USER_PRIORITY - 29)  
#define X_NDS_OS_PRIORITY_LEVEL_69         (X_MAX_USER_PRIORITY - 29)  
#define X_NDS_OS_PRIORITY_LEVEL_70         (X_MAX_USER_PRIORITY - 30)  /* Harmonizer Parser task  */
#define X_NDS_OS_PRIORITY_LEVEL_71         (X_MAX_USER_PRIORITY - 31)  /* Harmonizer Receive task */
#define X_NDS_OS_PRIORITY_LEVEL_72         (X_MAX_USER_PRIORITY - 32)  /* Harmonizer Respond task */
#define X_NDS_OS_PRIORITY_LEVEL_73         (X_MAX_USER_PRIORITY - 33)  /* Harmonizer FS Tests task #1 */   
#define X_NDS_OS_PRIORITY_LEVEL_74         (X_MAX_USER_PRIORITY - 34)  /* Harmonizer FS Tests task #2 */
#define X_NDS_OS_PRIORITY_LEVEL_75         (X_MAX_USER_PRIORITY - 35)  /* Harmonizer FS Tests task #3 */
#define X_NDS_OS_PRIORITY_LEVEL_76         (X_MAX_USER_PRIORITY - 36)
#define X_NDS_OS_PRIORITY_LEVEL_77         (X_MAX_USER_PRIORITY - 37) 
#define X_NDS_OS_PRIORITY_LEVEL_78         (X_MAX_USER_PRIORITY - 38)  
#define X_NDS_OS_PRIORITY_LEVEL_79         (X_MAX_USER_PRIORITY - 39)  
#define X_NDS_OS_PRIORITY_LEVEL_80         (X_MAX_USER_PRIORITY - 40)  /* DB task */
#define X_NDS_OS_PRIORITY_LEVEL_81         (X_MAX_USER_PRIORITY - 41)  /* MLC/Bdom task */
#define X_NDS_OS_PRIORITY_LEVEL_82         (X_MAX_USER_PRIORITY - 42)  /* Series Engine task */
#define X_NDS_OS_PRIORITY_LEVEL_83         (X_MAX_USER_PRIORITY - 43) 
#define X_NDS_OS_PRIORITY_LEVEL_84         (X_MAX_USER_PRIORITY - 44) 
#define X_NDS_OS_PRIORITY_LEVEL_85         (X_MAX_USER_PRIORITY - 45)  
#define X_NDS_OS_PRIORITY_LEVEL_86         (X_MAX_USER_PRIORITY - 46)      
#define X_NDS_OS_PRIORITY_LEVEL_87         (X_MAX_USER_PRIORITY - 46)   
#define X_NDS_OS_PRIORITY_LEVEL_88         (X_MAX_USER_PRIORITY - 46)   
#define X_NDS_OS_PRIORITY_LEVEL_89         (X_MAX_USER_PRIORITY - 46)  
#define X_NDS_OS_PRIORITY_LEVEL_90         (X_MAX_USER_PRIORITY - 46)  
#define X_NDS_OS_PRIORITY_LEVEL_91         (X_MAX_USER_PRIORITY - 46)  
#define X_NDS_OS_PRIORITY_LEVEL_92         (X_MAX_USER_PRIORITY - 46)   
#define X_NDS_OS_PRIORITY_LEVEL_93         (X_MAX_USER_PRIORITY - 46)   
#define X_NDS_OS_PRIORITY_LEVEL_94         (X_MAX_USER_PRIORITY - 46)  
#define X_NDS_OS_PRIORITY_LEVEL_95         (X_MAX_USER_PRIORITY - 46)     
#define X_NDS_OS_PRIORITY_LEVEL_96         (X_MAX_USER_PRIORITY - 46)       
#define X_NDS_OS_PRIORITY_LEVEL_97         (X_MAX_USER_PRIORITY - 46) 
#define X_NDS_OS_PRIORITY_LEVEL_98         (X_MAX_USER_PRIORITY - 47) /* Housekeeping task */
#define X_NDS_OS_PRIORITY_LEVEL_99         (X_MAX_USER_PRIORITY - 48)  /* Watchdog task */


#define X_NDS_OS_TICKS_PER_SECOND   1000

#define X_NDS_MAX_TASK 16

#define X_NDS_MAX_PROC_NAME 16
#define X_NDS_MAX_SEM_NAME  5

#define X_MAX_QUEUE_ITEM_SIZE 128 /* Bytes - reduced from 400*/

#define X_STACK_SIZE      0x4000
#define X_QUEUE_SIZE      100

#ifdef XTV_HARM_CNX_KAL_MAX_XTV_MESSAGES_600
#define X_MAX_XTV_MESSAGES  600
#elif XTV_HARM_CNX_KAL_MAX_XTV_MESSAGES_650
#define X_MAX_XTV_MESSAGES  650
#elif XTV_HARM_CNX_KAL_MAX_XTV_MESSAGES_700
#define X_MAX_XTV_MESSAGES  700
#elif XTV_HARM_CNX_KAL_MAX_XTV_MESSAGES_750
#define X_MAX_XTV_MESSAGES  750
#elif XTV_HARM_CNX_KAL_MAX_XTV_MESSAGES_800
#define X_MAX_XTV_MESSAGES  800
#else
#define X_MAX_XTV_MESSAGES  500
#endif

#define X_NDS_MAX_QUEUES_SIZE_IN_BYTES  (X_MAX_XTV_MESSAGES * X_MAX_QUEUE_ITEM_SIZE)

#define OS_CONSUME_STACK_SIZE 1024

#endif            /* H_X_CNXT_KAL */
