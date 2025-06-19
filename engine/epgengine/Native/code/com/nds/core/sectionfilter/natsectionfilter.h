/* *****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.                                                                                          *
*                                                                                                                                        *
*  P R O P R I E T A R Y        C O N F I D E N T I A L                                                               *
*                                                                                                                                        *
*  The copyright of this document is vested in NDS Ltd. without                                                *
*  whose prior written permission its contents must not be published,adapted                            *
*  or reproduced in any form or disclosed or issued to any third party.                                      *
********************************************************************************
*  Project Name        :  EPGEngine                                                                                         *
*  Task/Module Name    :  Section Filter Native implementation                                                *
*  File Name           :  natsectionfilter.c                                                                                   *
*  Author              :  Kunal Kishor                                                                                          *
********************************************************************************/
#ifndef _NAT_SECTIONFILTER_H_

#define _NAT_SECTIONFILTER_H_
typedef struct _JNI_SECTION_FILTER{
    jobject filterParams;
    jobject sectionFilterHandler;
   jint handle;
}JNI_SECTION_FILTER;

typedef struct _JNI_SECTION{
    jbyteArray jSectionData;
}JNI_SECTION;

typedef struct _JNI_SECTION_FILTER_PARAMS
{
    jbyteArray posFilterDef;
    jbyteArray posFilterMask;
    jbyteArray negFilterDef;
    jint pid;
    jint timeOut;
    jint filterType;
    jint numOfSection;
}JNI_SECTION_FILTER_PARAMS;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_SECTION_FILTER* JNI_SECTION_FILTER_REF;
    typedef JNI_SECTION_FILTER_PARAMS* JNI_SECTION_FILTER_PARAMS_REF;
    typedef JNI_SECTION* JNI_SECTION_REF;
#else
    typedef jobject JNI_SECTION_FILTER_REF;
    typedef jobject JNI_SECTION_FILTER_PARAMS_REF;
    typedef jobject JNI_SECTION_REF;
#endif

#define NATSECTIONFILTER_natPopulateSection \
    Java_com_nds_core_mpeg_sections_SectionImpl_natPopulateSection

#define NATSECTIONFILTER_natPopulateSectionData \
    Java_com_nds_core_mpeg_sections_SectionFilterManagerImpl_natPopulateSectionData

#define NATSECTIONFILTER_natGetNumberOfSection \
    Java_com_nds_core_mpeg_sections_SectionFilterManagerImpl_natGetNumberOfSection

#define NATSECTIONFILTER_natDisposeAllSectionFilter \
    Java_com_nds_core_mpeg_sections_SectionFilterManagerImpl_natDisposeAllSectionFilter

#define NATSECTIONFILTER_natStop \
    Java_com_nds_core_mpeg_sections_SectionFilterImpl_natStop

#define NATSECTIONFILTER_natStart \
    Java_com_nds_core_mpeg_sections_SectionFilterImpl_natStart

#define NATSECTIONFILTER_natFreeSection \
    Java_com_nds_core_mpeg_sections_SectionFilterImpl_natFreeSection

#endif /*_NAT_SECTIONFILTER_H_*/

