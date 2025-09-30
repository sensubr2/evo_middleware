/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaPrice.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Price H for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.2  $$Author:   vimaladhithank  $$Date:   Jun 20 2006 13:02:08  $
*
******************************************************************************/
#ifndef CAPRICE_H
#define CAPRICE_H

/**************
* Prototypes  *
**************/
#define DVB_UNICODE_PREFIX     0x11
#define UNICODE_STR_LENGTH     1024
#define DVB_NEW_LINE_SB     0x8A
#define DVB_NEW_LINE_DB     0xE08A
#define DVB_EMPHASIS_ON_SB  0x86
#define DVB_EMPHASIS_ON_DB  0xE086
#define DVB_EMPHASIS_OFF_SB 0x87
#define DVB_EMPHASIS_OFF_DB 0xE087

GCA_STATUS CurrencyUnitsToPriceString(USHORT currency_units, CA_DATA *price_string);
GCA_STATUS CapriceToCurrencyUnits(CA_PRICE *ca_price, USHORT *units);
GCA_STATUS GetPriceStr(ULONG price,CA_DATA *price_str,CA_PRICE_DISPLAY *currency_format);

#endif /*CAPRICE_H*/
