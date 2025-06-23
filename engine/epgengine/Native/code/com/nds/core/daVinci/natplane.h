/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Plane Module                                        *
*  File Name           :  natplane.h                                          *
*  Author              :  Uvaraja Pandian                                     *
*  Originated          :                                                      *
*                      :                                                      *
*******************************************************************************/

#ifndef __NAT_PLANE__H__
#define __NAT_PLANE__H__

typedef struct _JNI_PLANE
{
   jobject jname;
   jobject jlocation;
   jobject jdimension; 
   jint id;
   jint jzIndex;
   jint jglobalAlpha;
   jint jvisibility;
   jint disposed;
   jint planeNameCounter;
} JNI_PLANE;

#endif /* !__NAT_PLANE__H__ */

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_PLANE *JNI_PLANE_OBJREF;
#else
    typedef jobject JNI_PLANE_OBJREF;
#endif
