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
*  Project Name        :DVB-T2
*  Task/Module Name    :DVBT2 MOCK Implementation
*  File Name           :dvbt2_nit.c
*  Author              :Ramesh Arsam
*  Originated          :29/04/2011
*
*  Description         :This file will have all the API's with mock
*                       implementation.
*
******************************************************************************/
#ifndef __DVBT2_MOCK_H_
#define __DVBT2_MOCK_H_

#define DVBT2_SET_STATUS(status, field) ((status) |= (field))       /*sets the filed in status*/
#define DVBT2_RESET_STATUS(status, field) ((status) &= ~(field))    /*resets the filed in the status*/
#define DVBT2_STATUS_SET(status, field) ((status) & (field))        /*inspects the field in the status*/
#define DVBT2_RESET_ALL(status) ((status) &= (0x0))                 /*resets the status*/

#define DVBT2_MOCK_NIT      (0x00000001) /*bit 0*/
#define DVBT2_MOCK_BAT      (0x00000002) /*bit 1*/
#define DVBT2_MOCK_SDTA       (0x00000004) /*bit 2*/


#define HDIRequestDigitalLockXt(device_no, request_p) DVBT2Mock_HDIRequestDigitalLockXt(device_no, request_p)
#define HDIGetDigitalTuneTpsXt(mode, device_no, tps_info_p) DVBT2Mock_HDIGetDigitalTuneTpsXt(mode, device_no, tps_info_p)
#define HDIGetDigitalTunePlpListXt(mode, device_no, digital_status_p, plp_info_p) DVBT2Mock_HDIGetDigitalTunePlpListXt(mode, device_no, digital_status_p, plp_info_p)

#define HDIRequestSectionAcquisitionXt(device_no, sub_table_filter_params_p, acquisition_filter_params_p, event_qualifier, request_tag, acquisition_tag_p) DVBT2Mock_HDIRequestSectionAcquisitionXt(device_no, sub_table_filter_params_p, acquisition_filter_params_p, event_qualifier, request_tag, acquisition_tag_p)
//#define HDIActivateRfFrontEndXt(xconnection,front_end, device_no) DVBT2Mock_HDIActivateRfFrontEndXt(xconnection,front_end, device_no)

#endif

