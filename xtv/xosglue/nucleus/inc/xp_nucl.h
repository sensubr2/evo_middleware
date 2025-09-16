/********************************************************************
 * PORTNUCL.H
 * ----------
 * Digital Verifier - NUCLEUS related definitions in portable format .
 *
 * (C)Copyright 1997 News Datacom Research Ltd - All Rights Reserved.
 *
 * Created by Leonid Sandler, July 1997
 *******************************************************************/
#ifndef H_XPORTNEC_NUCL
#define H_XPORTNEC_NUCL


/* Real Time kernel dependent include files */
#include "nucleus.h"
#ifndef NUCLDRV_INCLUDED
#include "nucldrv.h"
#endif

#define X_NDS_OS_PRIORITY_LEVEL_00          0 /*Watchdog high task*/
#define X_NDS_OS_PRIORITY_LEVEL_01          1   
#define X_NDS_OS_PRIORITY_LEVEL_02          2     
#define X_NDS_OS_PRIORITY_LEVEL_03          3     
#define X_NDS_OS_PRIORITY_LEVEL_04          4 
#define X_NDS_OS_PRIORITY_LEVEL_05          5  
#define X_NDS_OS_PRIORITY_LEVEL_06          6 
#define X_NDS_OS_PRIORITY_LEVEL_07          7 
#define X_NDS_OS_PRIORITY_LEVEL_08          8   /* Metadata Verifier task */
#define X_NDS_OS_PRIORITY_LEVEL_09          9 
#define X_NDS_OS_PRIORITY_LEVEL_10          10  /* Harmonizer tasks - old version */  
#define X_NDS_OS_PRIORITY_LEVEL_11          11
#define X_NDS_OS_PRIORITY_LEVEL_12          12
#define X_NDS_OS_PRIORITY_LEVEL_13          148 /*->148*//* For COREL LED task */
#define X_NDS_OS_PRIORITY_LEVEL_14          14
#define X_NDS_OS_PRIORITY_LEVEL_15          15  /* Rasp high task */     
#define X_NDS_OS_PRIORITY_LEVEL_16          16     
#define X_NDS_OS_PRIORITY_LEVEL_17          17
#define X_NDS_OS_PRIORITY_LEVEL_18          18 
#define X_NDS_OS_PRIORITY_LEVEL_19          19 
#define X_NDS_OS_PRIORITY_LEVEL_20          20  /* Metadata Play task */
#define X_NDS_OS_PRIORITY_LEVEL_21          21 
#define X_NDS_OS_PRIORITY_LEVEL_22          22
#define X_NDS_OS_PRIORITY_LEVEL_23          23
#define X_NDS_OS_PRIORITY_LEVEL_24          24
#define X_NDS_OS_PRIORITY_LEVEL_25          25     
#define X_NDS_OS_PRIORITY_LEVEL_26          26     
#define X_NDS_OS_PRIORITY_LEVEL_27          27
#define X_NDS_OS_PRIORITY_LEVEL_28          28 
#define X_NDS_OS_PRIORITY_LEVEL_29          30 
#define X_NDS_OS_PRIORITY_LEVEL_30          32
#define X_NDS_OS_PRIORITY_LEVEL_31          34
#define X_NDS_OS_PRIORITY_LEVEL_32          36
#define X_NDS_OS_PRIORITY_LEVEL_33          39
#define X_NDS_OS_PRIORITY_LEVEL_34          42
#define X_NDS_OS_PRIORITY_LEVEL_35          45     
#define X_NDS_OS_PRIORITY_LEVEL_36          48     
#define X_NDS_OS_PRIORITY_LEVEL_37          51
#define X_NDS_OS_PRIORITY_LEVEL_38          54 
#define X_NDS_OS_PRIORITY_LEVEL_39          57 
#define X_NDS_OS_PRIORITY_LEVEL_40          60
#define X_NDS_OS_PRIORITY_LEVEL_41          60
#define X_NDS_OS_PRIORITY_LEVEL_42          60
#define X_NDS_OS_PRIORITY_LEVEL_43          64
#define X_NDS_OS_PRIORITY_LEVEL_44          68
#define X_NDS_OS_PRIORITY_LEVEL_45          72  /* CTM */ 
#define X_NDS_OS_PRIORITY_LEVEL_46          76     
#define X_NDS_OS_PRIORITY_LEVEL_47          80
#define X_NDS_OS_PRIORITY_LEVEL_48          84 
#define X_NDS_OS_PRIORITY_LEVEL_49          88 
#define X_NDS_OS_PRIORITY_LEVEL_50          92 /* MSP TBD check what priority PSC is using MSP ahould be one lower than PSC*/
#define X_NDS_OS_PRIORITY_LEVEL_51          96 /*D2d*/
#define X_NDS_OS_PRIORITY_LEVEL_52          100
#define X_NDS_OS_PRIORITY_LEVEL_53          104 /*D2s*/
#define X_NDS_OS_PRIORITY_LEVEL_54          108
#define X_NDS_OS_PRIORITY_LEVEL_55          112     
#define X_NDS_OS_PRIORITY_LEVEL_56          116     
#define X_NDS_OS_PRIORITY_LEVEL_57          120
#define X_NDS_OS_PRIORITY_LEVEL_58          120 
#define X_NDS_OS_PRIORITY_LEVEL_59          120 
#define X_NDS_OS_PRIORITY_LEVEL_60          124
#define X_NDS_OS_PRIORITY_LEVEL_61          126
#define X_NDS_OS_PRIORITY_LEVEL_62          128
#define X_NDS_OS_PRIORITY_LEVEL_63          130
#define X_NDS_OS_PRIORITY_LEVEL_64          133
#define X_NDS_OS_PRIORITY_LEVEL_65          136     
#define X_NDS_OS_PRIORITY_LEVEL_66          138     
#define X_NDS_OS_PRIORITY_LEVEL_67          141
#define X_NDS_OS_PRIORITY_LEVEL_68          143 
#define X_NDS_OS_PRIORITY_LEVEL_69          145 
#define X_NDS_OS_PRIORITY_LEVEL_70          92   /*used to be 92 for RPC*/
#define X_NDS_OS_PRIORITY_LEVEL_71          92   /*used to be 92 for RPC*/
#define X_NDS_OS_PRIORITY_LEVEL_72          92   /*used to be 92 for RPC*/
#define X_NDS_OS_PRIORITY_LEVEL_73          92   /*used to be 92 for RPC*/  
#define X_NDS_OS_PRIORITY_LEVEL_74          92   /*used to be 92 for RPC*/  
#define X_NDS_OS_PRIORITY_LEVEL_75          92   /*used to be 92 for RPC*/
#define X_NDS_OS_PRIORITY_LEVEL_76          148 /*XCS*/
#define X_NDS_OS_PRIORITY_LEVEL_77          148 /*MLC*/ 
#define X_NDS_OS_PRIORITY_LEVEL_78          148 
#define X_NDS_OS_PRIORITY_LEVEL_79          148   
#define X_NDS_OS_PRIORITY_LEVEL_80          148 /*DB flash*/ 
#define X_NDS_OS_PRIORITY_LEVEL_81          148   
#define X_NDS_OS_PRIORITY_LEVEL_82          148 /*BGTASK*/  
#define X_NDS_OS_PRIORITY_LEVEL_83          200   
#define X_NDS_OS_PRIORITY_LEVEL_84          210 /*Deviceman*/
#define X_NDS_OS_PRIORITY_LEVEL_85          220 /*OTV high level tasks(time service task)*/
#define X_NDS_OS_PRIORITY_LEVEL_86          221   
#define X_NDS_OS_PRIORITY_LEVEL_87          230  
#define X_NDS_OS_PRIORITY_LEVEL_88          235  
#define X_NDS_OS_PRIORITY_LEVEL_89          237 
#define X_NDS_OS_PRIORITY_LEVEL_90          238   /*OTV tasks + interpreter+currently TMM watchdog*/ 
#define X_NDS_OS_PRIORITY_LEVEL_91          238   
#define X_NDS_OS_PRIORITY_LEVEL_92          239   
#define X_NDS_OS_PRIORITY_LEVEL_93          241   
#define X_NDS_OS_PRIORITY_LEVEL_94          243   
#define X_NDS_OS_PRIORITY_LEVEL_95          245   
#define X_NDS_OS_PRIORITY_LEVEL_96          248      
#define X_NDS_OS_PRIORITY_LEVEL_97          251	     
#define X_NDS_OS_PRIORITY_LEVEL_98          254   
#define X_NDS_OS_PRIORITY_LEVEL_99          255 /*Watchdog low task*/

/*******************************************************************/
/* System dependent definitions								       */
/*******************************************************************/
#define X_NDS_OS_TICKS_PER_SECOND           1000

#if defined (XTVSER_CONFIG_WATCHDOG_ON)
#define NUMBER_WATCHDOG_TASKS 2
#else
#define NUMBER_WATCHDOG_TASKS 0
#endif

#if defined(XOSGLUE_CONFIG_32_TASKS) 
	#define X_NDS_MAX_TASK                      (32+NUMBER_WATCHDOG_TASKS)
#else
	#define X_NDS_MAX_TASK                      (16+NUMBER_WATCHDOG_TASKS)
#endif

/* Changed due to Tompson request, according to Ilan Maarec. see email attached to CQ143253*/
#define X_NDS_OS_TIME_SLICE                 X_NDS_OS_TICKS_PER_SECOND/50  /* 20mSec */

#endif            /* H_XPORTNEC_NUCL */
