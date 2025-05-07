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
*  Project Name        :MHC_SDLM
*  Task/Module Name    :SDLM_MHC_CLIENT
*  File Name           :sdlm_parsepait.h
*  Author              :Keerthana Rupanagudi
*  Originated          :27/10/2016
*
*  Description         :This file contains all the defines related to SDLM PARSEPAIT
*
******************************************************************************/

#ifndef INC_SDLM_PARSEPAIT__
#define INC_SDLM_PARSEPAIT__

/* @defines the maximum application name length */
#define MAX_APPNAME_LEN 255

/* @defines the maximum buffer size*/
#define Max_BUFFER_SIZE 64

/*The number of mandatory transport descriptors*/
#define MAX_TRANSPORT_DESC 3

/*Number of mandatory application descriptor fields*/
#define MAX_DESCRIPTOR_FIELD 4

/*max number of transport attributes*/
#define MAX_TRANSPORT_ATTRIBUTES 3

/*function used to parse the IB pait */
STATUS SDLM_ParseXMLData(const uint8_t *data, APP_INFO_LIST **list);

STATUS SDLM_ProcessPAITXMLVersion(const uint8_t *data, UBYTE* version);

#endif
