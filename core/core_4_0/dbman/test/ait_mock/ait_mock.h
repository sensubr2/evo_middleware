/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :AIT CUNIT
*  Task/Module Name    :AIT MOCK Task Flags and Function Declerations
*  File Name           :ait_mock.h
*  Author              :Tuttu Sunny
*  Originated          :29/04/2011
*
*  Description         :This file will Contains function declerations
*                       for AIT MOCK.
*
******************************************************************************/
#ifndef __INC_AIT_MOCK_CFG__
#define __INC_AIT_MOCK_CFG__

/* MACRO DECLERATIONS */
/* AIT events */
#define AIT_ST_PRESENT_EV       0x01
#define AIT_ST_NOT_PRESENT_EV   0x02
#define AIT_ST_UPDATING_EV      0x04
#define AIT_ST_NEW_EV           0x08
#define AIT_PMT_TIMEOUT_EV      0x10
#define AIT_TIMEOUT_EV          0x20

/* PMT and AIT table control flags */
#define GROUND_PMT              0x01
#define GROUND_AIT              0x02
#define REDIRECT_PMT            0x04
#define MUL_SEC_AIT             0x08
#define NO_APP_DESC_AIT         0x10
#define NO_APP_NAME_DESC_AIT    0x20
#define NO_TP_DESC_AIT          0x40

/* PMT types */
#define PMT_WITH_AIT_INFO               0x22
#define PMT_WITHOUT_AIT_INFO            0x23
#define PMT_WITH_AIT_INFO_VER_CHANGE    0x24
#define PMT_WITH_AIT_INFO_PID_CHANGE    0x25
#define PMT_WITH_AIT_INFO_NO_VER_CHANGE 0x26

/* AIT types */
#define AIT_SINGLE_SECTION              0x32
#define AIT_MULTIPLE_SECTION            0x33
#define AIT_NO_APP_DESC_SECTION         0x34
#define AIT_NO_APP_NAME_DESC_SECTION    0x35
#define AIT_NO_TP_DESC_SECTION          0x36

/* AIT event mask access macros */
#define AIT_SET_STATUS(status, field) (status |= (field))       /* sets a status field */
#define AIT_RESET_STATUS(status, field) (status &= ~(field))    /* reset a status field */
#define AIT_STATUS_SET(status, field) (status & (field))        /* inspects a status field */
#define AIT_RESET_ALL(status) (status &= 0x0)        /* resets all */

/* FUNCTION DECLERATIONS */
void AIT_Mock_AppManagerInit(void);
STATUS AITMock_SendNewVersionAIT(USHORT event_qualifier,
                                            TAG request_tag,
                                            XCONNECTION xconnection,
                                            UBYTE ait_type);
STATUS AITMock_SendNewVersionPMT(UBYTE pmt_type);
void AitMock_CalculateCrc(UBYTE *addr, ULONG length, ULONG *crc);
HDI_STATUS AITMock_HDIRequestMockAITSectionAcquisitionXt(DEVICE_NO device_no,
                                          SUB_TABLE_PARAMS *sub_table_filter_params_p,
                                          ACQUISITION_PARAMS *acquisition_filter_params_p,
                                          USHORT event_qualifier,
                                          TAG request_tag,
                                          TAG *acquisition_tag_p,
                                          XCONNECTION xconnection);

HDI_STATUS AITMock_HDIRequestMockPMTSectionAcquisitionXt(DEVICE_NO device_no,
                                          SUB_TABLE_PARAMS *sub_table_filter_params_p,
                                          ACQUISITION_PARAMS *acquisition_filter_params_p,
                                          USHORT event_qualifier,
                                          TAG request_tag,
                                          TAG *acquisition_tag_p,
                                          XCONNECTION xconnection);

HDI_STATUS AITMock_HDIRequestSectionAcquisitionXt(DEVICE_NO device_no,
                                          SUB_TABLE_PARAMS *sub_table_filter_params_p,
                                          ACQUISITION_PARAMS *acquisition_filter_params_p,
                                          USHORT event_qualifier,
                                          TAG request_tag,
                                          TAG *acquisition_tag_p,
                                          XCONNECTION xconnection);

#endif /* __INC_AIT_MOCK_CFG__ */

