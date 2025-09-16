/********************************************************************
 * PORTNUCL.H
 * ----------
 * Digital Verifier - NUCLEUS related definitions in portable format .
 *
 * (C)Copyright 1997 News Datacom Research Ltd - All Rights Reserved.
 *
 * Created by Leonid Sandler, July 1997
 *******************************************************************/
#ifndef H_AMSTRAD3_XPORTING
#define H_AMSTRAD3_XPORTING


/* Real Time kernel dependent include files */
#include "nucleus.h"
#ifndef NUCLDRV_INCLUDED
#include "nucldrv.h"
#endif

#define X_NDS_OS_PRIORITY_LEVEL_00          0  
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
#define X_NDS_OS_PRIORITY_LEVEL_13          13 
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
#define X_NDS_OS_PRIORITY_LEVEL_29          29 
#define X_NDS_OS_PRIORITY_LEVEL_30          30
#define X_NDS_OS_PRIORITY_LEVEL_31          31
#define X_NDS_OS_PRIORITY_LEVEL_32          32
#define X_NDS_OS_PRIORITY_LEVEL_33          33
#define X_NDS_OS_PRIORITY_LEVEL_34          34
#define X_NDS_OS_PRIORITY_LEVEL_35          35     
#define X_NDS_OS_PRIORITY_LEVEL_36          36     
#define X_NDS_OS_PRIORITY_LEVEL_37          37
#define X_NDS_OS_PRIORITY_LEVEL_38          38 
#define X_NDS_OS_PRIORITY_LEVEL_39          39 
#define X_NDS_OS_PRIORITY_LEVEL_40          40
#define X_NDS_OS_PRIORITY_LEVEL_41          41
#define X_NDS_OS_PRIORITY_LEVEL_42          42
#define X_NDS_OS_PRIORITY_LEVEL_43          43
#define X_NDS_OS_PRIORITY_LEVEL_44          44
#define X_NDS_OS_PRIORITY_LEVEL_45          45     
#define X_NDS_OS_PRIORITY_LEVEL_46          46     
#define X_NDS_OS_PRIORITY_LEVEL_47          47
#define X_NDS_OS_PRIORITY_LEVEL_48          48 
#define X_NDS_OS_PRIORITY_LEVEL_49          49 
#define X_NDS_OS_PRIORITY_LEVEL_50          50
#define X_NDS_OS_PRIORITY_LEVEL_51          51
#define X_NDS_OS_PRIORITY_LEVEL_52          52
#define X_NDS_OS_PRIORITY_LEVEL_53          53
#define X_NDS_OS_PRIORITY_LEVEL_54          54
#define X_NDS_OS_PRIORITY_LEVEL_55          55     
#define X_NDS_OS_PRIORITY_LEVEL_56          56     
#define X_NDS_OS_PRIORITY_LEVEL_57          57
#define X_NDS_OS_PRIORITY_LEVEL_58          58 
#define X_NDS_OS_PRIORITY_LEVEL_59          59 
#define X_NDS_OS_PRIORITY_LEVEL_60          60
#define X_NDS_OS_PRIORITY_LEVEL_61          61
#define X_NDS_OS_PRIORITY_LEVEL_62          62
#define X_NDS_OS_PRIORITY_LEVEL_63          63
#define X_NDS_OS_PRIORITY_LEVEL_64          64
#define X_NDS_OS_PRIORITY_LEVEL_65          65     
#define X_NDS_OS_PRIORITY_LEVEL_66          66     
#define X_NDS_OS_PRIORITY_LEVEL_67          67
#define X_NDS_OS_PRIORITY_LEVEL_68          68 
#define X_NDS_OS_PRIORITY_LEVEL_69          69 
#define X_NDS_OS_PRIORITY_LEVEL_70          92   /* Harmonizer Parser task  */
#define X_NDS_OS_PRIORITY_LEVEL_71          92   /* Harmonizer Receive task */
#define X_NDS_OS_PRIORITY_LEVEL_72          92   /* Harmonizer Respond task */
#define X_NDS_OS_PRIORITY_LEVEL_73          92   /* Harmonizer FS Tests task #1 */  
#define X_NDS_OS_PRIORITY_LEVEL_74          92   /* Harmonizer FS Tests task #2 */  
#define X_NDS_OS_PRIORITY_LEVEL_75          92   /* Harmonizer FS Tests task #3 */
#define X_NDS_OS_PRIORITY_LEVEL_76          94   
#define X_NDS_OS_PRIORITY_LEVEL_77          96   
#define X_NDS_OS_PRIORITY_LEVEL_78          98 
#define X_NDS_OS_PRIORITY_LEVEL_79          99   
#define X_NDS_OS_PRIORITY_LEVEL_80          99   /* DB task */
#define X_NDS_OS_PRIORITY_LEVEL_81          99   /* MLC/Bdom task */
#define X_NDS_OS_PRIORITY_LEVEL_82          99   /* Series Engine task */
#define X_NDS_OS_PRIORITY_LEVEL_83          99   
#define X_NDS_OS_PRIORITY_LEVEL_84          99   
#define X_NDS_OS_PRIORITY_LEVEL_85          99   
#define X_NDS_OS_PRIORITY_LEVEL_86          99   
#define X_NDS_OS_PRIORITY_LEVEL_87          99  
#define X_NDS_OS_PRIORITY_LEVEL_88          99  
#define X_NDS_OS_PRIORITY_LEVEL_89          99 
#define X_NDS_OS_PRIORITY_LEVEL_90          99   
#define X_NDS_OS_PRIORITY_LEVEL_91          99   
#define X_NDS_OS_PRIORITY_LEVEL_92          99   
#define X_NDS_OS_PRIORITY_LEVEL_93          99   
#define X_NDS_OS_PRIORITY_LEVEL_94          99   
#define X_NDS_OS_PRIORITY_LEVEL_95          99   
#define X_NDS_OS_PRIORITY_LEVEL_96          99       
#define X_NDS_OS_PRIORITY_LEVEL_97          99   
#define X_NDS_OS_PRIORITY_LEVEL_98         100   /* XTV Housekeeping task */
#define X_NDS_OS_PRIORITY_LEVEL_99         101   

/*******************************************************************/
/* System dependent definitions								       */
/*******************************************************************/
#define X_NDS_OS_TICKS_PER_SECOND   100
#define X_NDS_MAX_TASK 16

#endif            /* H_AMSTRAD3_XPORTING */
