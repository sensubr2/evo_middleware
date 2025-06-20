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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Section Filtering stub                              *
*  File Name           :  sectionfilterserver.h                               *
*  Author              :  Jason Cui                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG section filter request   *
*                      :                                                      *
*                                                                             *
******************************************************************************/
#ifndef _SECTION_FILTER_SERVER_H_
#define _SECTION_FILTER_SERVER_H_

/*****************************************************************************
* Function Name : ENGAPISectionFilterStart_Stub
* Description   : Refers to ENGAPISectionFilterStart
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterStart_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterStop_Stub
* Description   : Refers to ENGAPISectionFilterStop
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterStop_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetLength_Stub
* Description   : Refers to ENGAPISectionFilterGetLength
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterGetLength_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetData_Stub
* Description   : Refers to ENGAPISectionFilterGetData
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterGetData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterFreeSection_Stub
* Description   : Refers to ENGAPISectionFilterFreeSection
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterFreeSection_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterDisposeAll_Stub
* Description   : Refers to ENGAPISectionFilterDisposeAll
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterDisposeAll_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetTableSize_Stub
* Description   : Refers to ENGAPISectionFilterGetTableSize
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterGetTableSize_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetTableData_Stub
* Description   : Refers to ENGAPISectionFilterGetTableData
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterGetTableData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
* Function Name : ENGAPISectionFilterRegisterHandler_Stub
* Description   : Refers to ENGAPISectionFilterRegisterHandler
*
* Parameters    : Handler arguments
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS ENGAPISectionFilterRegisterHandler_Stub(BOOLEAN reg, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

#endif /* _SECTION_FILTER_SERVER_H_ */

