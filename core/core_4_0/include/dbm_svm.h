/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    svm
*  File Name           :    dbm_svm.h
*  Author              :    Rajendran Jothivel
*  Creation Date       :    20/04/12
*
*  Description         :    This file contains the functiopn prototypes of dbman which is exposed to SVM
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   jothivelr  $$Date:   Apr 20 2012 11:51:14  $
*
******************************************************************************/
#ifndef __DBM_SVM_H__
#define __DBM_SVM_H__

typedef enum{
    NIT_TABLE=0,
    BAT_TABLE,
    PAT_TABLE,
    PMT_TABLE,
    EITPF_TABLE,
    EITREF_TABLE,
    EITSC_TABLE,
    EITPFO_TABLE,
    OOB_TABLE,
    SDT_TABLE,
    SDTA_TABLE,
    TDT_TABLE,
    TOT_TABLE,
    AZ_TABLE,
    PPV_TABLE,
    PDT_TABLE,
    CDT_TABLE,
    DSMCC_TABLE,
    AIT_TABLE,
    DEA_TABLE,
    EIT_TABLE,
    CAT_TABLE,
    SKEVTB_TABLE
}TABLES;

/*! EIT list types */
typedef enum
{
    EIT_LIST_TYPE_NONE = 0x00,        /* None */
    EIT_LIST_TYPE_IP = 0x01,          /* EIT for IP frontend */
    EIT_LIST_TYPE_SATELLITE = 0x02,   /* EIT for SAT frontend */
    EIT_LIST_TYPE_CABLE = 0x04,       /* EIT for Cable frontend */
    EIT_LIST_TYPE_TERRESTRIAL = 0x08, /* EIT for Terrestrial frontend */
    EIT_LIST_TYPE_ALL = 0xFF          /* EIT for All frontend types */
} EIT_LIST_TYPE;

BOOLEAN DBMAN_CheckTableAvailabilityFromTid(UBYTE table_id);
STATUS DBMAN_DisableAllEitServices(TABLE_TYPE table, EIT_LIST_TYPE eit_list_types);


#endif /* __DBM_SVM_H__ */

