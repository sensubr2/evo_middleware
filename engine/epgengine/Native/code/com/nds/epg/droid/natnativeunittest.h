/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems               
*                                                                            
*            P R O P R I E T A R Y       C O N F I D E N T I A L              
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       
* without whose prior written permission its contents must not be published,  
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*                                                                           
*  Project Name        :  Droid support for native                                         
*  Task/Module Name    :                          
*  File Name           :  natnativetestcase.h                            
*  Author              :  ashwinn                                      
*  Originated          :                                             
*                                                                           
*  Description         :                                                     
*
******************************************************************************/


#ifndef _NAT_NATIVEUNITTEST_H_
#define _NAT_NATIVEUNITTEST_H_

typedef struct _NATIVE_PARAM{
    jstring name;
    jstring 	stringValue;
    ULONG 	intValue;
    BYTE type;
}NATIVE_PARAM;
#ifndef FEATURE_STANDARD_JNI
	typedef NATIVE_PARAM* NATIVE_PARAM_OBJREF;
#else
	typedef jobject NATIVE_PARAM_OBJREF;
#endif

#define NATNATIVEUNITTEST_natExecuteNativeTestCase\
        Java_com_nds_epg_droid_NativeTestCaseExecutor_natExecuteNativeTestCase

#define NATNATIVEUNITTEST_natSetNativeTestCaseStatusCallback\
        Java_com_nds_epg_droid_NativeTestCaseExecutor_natSetNativeTestCaseStatusCallback

#define NATNATIVEUNITTEST_natStopNativeTestCase\
        Java_com_nds_epg_droid_NativeTestCaseExecutor_natStopNativeTestCase
        
#endif /*_NAT_NATIVEUNITTEST_H_*/


