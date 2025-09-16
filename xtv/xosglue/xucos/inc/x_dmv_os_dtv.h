/********************************************************************
 * xP_DMV_OS.H
 * ----------
 * Digital Verifier - xuCOS related definitions in portable format .
 *
 * (C)Copyright 2003 News Datacom Research Ltd - All Rights Reserved.
 *
 * Created by David Salis, April 2003
 *******************************************************************/
#ifndef H_XPORTUCOS
#define H_XPORTUCOS

#define X_NDS_TASK_NOT_IN_USE	-1

/* Real Time kernel dependent include files */
#include    "ucos.h"

/*******************************************************************/
/* Tasks priorities for xuCOS for Windows                           */
/*******************************************************************/

#define X_NDS_OS_PRIORITY_LEVEL_00          0  
#define X_NDS_OS_PRIORITY_LEVEL_01          5   
#define X_NDS_OS_PRIORITY_LEVEL_02          10     
#define X_NDS_OS_PRIORITY_LEVEL_03          15    
#define X_NDS_OS_PRIORITY_LEVEL_04          20
#define X_NDS_OS_PRIORITY_LEVEL_05          25  
#define X_NDS_OS_PRIORITY_LEVEL_06          27
#define X_NDS_OS_PRIORITY_LEVEL_07          29 
#define X_NDS_OS_PRIORITY_LEVEL_08          30  /* Metadata Verifier task */
#define X_NDS_OS_PRIORITY_LEVEL_09          31 
#define X_NDS_OS_PRIORITY_LEVEL_10          35    
#define X_NDS_OS_PRIORITY_LEVEL_11          40
#define X_NDS_OS_PRIORITY_LEVEL_12          43
#define X_NDS_OS_PRIORITY_LEVEL_13          43
#define X_NDS_OS_PRIORITY_LEVEL_14          44
#define X_NDS_OS_PRIORITY_LEVEL_15          45  /* Rasp high task */     
#define X_NDS_OS_PRIORITY_LEVEL_16          45     
#define X_NDS_OS_PRIORITY_LEVEL_17          46
#define X_NDS_OS_PRIORITY_LEVEL_18          46 
#define X_NDS_OS_PRIORITY_LEVEL_19          47 
#define X_NDS_OS_PRIORITY_LEVEL_20          47  /* Metadata Play task */
#define X_NDS_OS_PRIORITY_LEVEL_21          48
#define X_NDS_OS_PRIORITY_LEVEL_22          49
#define X_NDS_OS_PRIORITY_LEVEL_23          50
#define X_NDS_OS_PRIORITY_LEVEL_24          51
#define X_NDS_OS_PRIORITY_LEVEL_25          52     
#define X_NDS_OS_PRIORITY_LEVEL_26          53     
#define X_NDS_OS_PRIORITY_LEVEL_27          54
#define X_NDS_OS_PRIORITY_LEVEL_28          55 
#define X_NDS_OS_PRIORITY_LEVEL_29          56 
#define X_NDS_OS_PRIORITY_LEVEL_30          57
#define X_NDS_OS_PRIORITY_LEVEL_31          58
#define X_NDS_OS_PRIORITY_LEVEL_32          59
#define X_NDS_OS_PRIORITY_LEVEL_33          60
#define X_NDS_OS_PRIORITY_LEVEL_34          61
#define X_NDS_OS_PRIORITY_LEVEL_35          62     
#define X_NDS_OS_PRIORITY_LEVEL_36          63     
#define X_NDS_OS_PRIORITY_LEVEL_37          64
#define X_NDS_OS_PRIORITY_LEVEL_38          65 
#define X_NDS_OS_PRIORITY_LEVEL_39          66 
#define X_NDS_OS_PRIORITY_LEVEL_40          67
#define X_NDS_OS_PRIORITY_LEVEL_41          68
#define X_NDS_OS_PRIORITY_LEVEL_42          69
#define X_NDS_OS_PRIORITY_LEVEL_43          70
#define X_NDS_OS_PRIORITY_LEVEL_44          71
#define X_NDS_OS_PRIORITY_LEVEL_45          72     
#define X_NDS_OS_PRIORITY_LEVEL_46          73     
#define X_NDS_OS_PRIORITY_LEVEL_47          193 /* Jungo - mapped to OS20 task priority 19 */
#define X_NDS_OS_PRIORITY_LEVEL_48          185 /* Jungo - mapped to OS20 task priority 20 */
#define X_NDS_OS_PRIORITY_LEVEL_49          168 /* Jungo - mapped to OS20 task priority 21 */
#define X_NDS_OS_PRIORITY_LEVEL_50          164 /* Jungo - mapped to OS20 task priority 23 */
#define X_NDS_OS_PRIORITY_LEVEL_51          162 /* Jungo - mapped to OS20 task priority 24 */
#define X_NDS_OS_PRIORITY_LEVEL_52          79
#define X_NDS_OS_PRIORITY_LEVEL_53          80
#define X_NDS_OS_PRIORITY_LEVEL_54          81
#define X_NDS_OS_PRIORITY_LEVEL_55          82     
#define X_NDS_OS_PRIORITY_LEVEL_56          83     
#define X_NDS_OS_PRIORITY_LEVEL_57          84
#define X_NDS_OS_PRIORITY_LEVEL_58          85 
#define X_NDS_OS_PRIORITY_LEVEL_59          86 
#define X_NDS_OS_PRIORITY_LEVEL_60          87
#define X_NDS_OS_PRIORITY_LEVEL_61          88
#define X_NDS_OS_PRIORITY_LEVEL_62          89
#define X_NDS_OS_PRIORITY_LEVEL_63          90
#define X_NDS_OS_PRIORITY_LEVEL_64          91
#define X_NDS_OS_PRIORITY_LEVEL_65          92     
#define X_NDS_OS_PRIORITY_LEVEL_66          93     
#define X_NDS_OS_PRIORITY_LEVEL_67          94
#define X_NDS_OS_PRIORITY_LEVEL_68          95	 
#define X_NDS_OS_PRIORITY_LEVEL_69          96 
#define X_NDS_OS_PRIORITY_LEVEL_70          96   /* Harmonizer Parser task  */
#define X_NDS_OS_PRIORITY_LEVEL_71          97   /* Harmonizer Receive task */
#define X_NDS_OS_PRIORITY_LEVEL_72          98   /* Harmonizer Respond task */
/* 
Shai: probelem both RPC and Harmonizer FS Tests task #1, #2  use priorities
X_NDS_OS_PRIORITY_LEVEL_73 and X_NDS_OS_PRIORITY_LEVEL_74 with respect to the order
meanwhile we don't use FS Test tasks in directv.
*/  
#define X_NDS_OS_PRIORITY_LEVEL_73         106   /* RPC Task 1 / FS Tests task #1   */
#define X_NDS_OS_PRIORITY_LEVEL_74         107   /* RPC Task 2 / FS Tests task #2   */  
#define X_NDS_OS_PRIORITY_LEVEL_75         108   /*				 FS Tests task #3   */
#define X_NDS_OS_PRIORITY_LEVEL_76         110   /* XTVFS deletion task */
#define X_NDS_OS_PRIORITY_LEVEL_77         216   
#define X_NDS_OS_PRIORITY_LEVEL_78         222	 /* PSC for DirecTV */
#define X_NDS_OS_PRIORITY_LEVEL_79         224   
#define X_NDS_OS_PRIORITY_LEVEL_80         240   /* NewDB task */
#define X_NDS_OS_PRIORITY_LEVEL_81         241   /* Future - MLC/Bdom task */
#define X_NDS_OS_PRIORITY_LEVEL_82         242   /* Future -Series Engine task */
#define X_NDS_OS_PRIORITY_LEVEL_83         243   
#define X_NDS_OS_PRIORITY_LEVEL_84         243   
#define X_NDS_OS_PRIORITY_LEVEL_85         243   
#define X_NDS_OS_PRIORITY_LEVEL_86         244   
#define X_NDS_OS_PRIORITY_LEVEL_87         244  
#define X_NDS_OS_PRIORITY_LEVEL_88         245  
#define X_NDS_OS_PRIORITY_LEVEL_89         245 
#define X_NDS_OS_PRIORITY_LEVEL_90         246   
#define X_NDS_OS_PRIORITY_LEVEL_91         246  
#define X_NDS_OS_PRIORITY_LEVEL_92         247   
#define X_NDS_OS_PRIORITY_LEVEL_93         247   
#define X_NDS_OS_PRIORITY_LEVEL_94         247   
#define X_NDS_OS_PRIORITY_LEVEL_95         247   
#define X_NDS_OS_PRIORITY_LEVEL_96         247       
#define X_NDS_OS_PRIORITY_LEVEL_97         247   
#define X_NDS_OS_PRIORITY_LEVEL_98         247   /* XTV Housekeeping task */
#define X_NDS_OS_PRIORITY_LEVEL_99         255   

/*******************************************************************/
/* System dependend definitions for uCOS for Windows               */
/*******************************************************************/

#define X_NDS_OS_TICKS_PER_SECOND   100
#define X_NDS_MAX_TASK 16

#ifndef X_NDS_MAX_SEM
#define X_NDS_MAX_SEM 40
#endif /* X_NDS_MAX_SEM */

#endif            /* H_PORTWCOS */
