/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :
*  File Name           :  criddoc- crid document structure
*  Author              :
*  Originated          :  10/03/02  11:00:00
*
*  Description         : Analyze Series DTD
*					   :
*                      : 
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 8 $$Author: Dkharito $$Date: 2/17/04 7:51p $
*
******************************************************************************/


/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/inc/CRIDDOC.H $						
*$Author: Dkharito $ 	mkrause											
*$Date: 2/17/04 7:51p $ 						
*$Modtime: 2/15/04 7:51p $ 	
*$Revision: 8 $ 	VSS version number							
*$Workfile: CRIDDOC.H $ 	File name										
*$History: CRIDDOC.H $ 	File history, VSS format						
 * 
 * *****************  Version 8  *****************
 * User: Dkharito     Date: 2/17/04    Time: 7:51p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3.1/XTVSer/Series/inc
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/27/03    Time: 3:30p
 * Updated in $/Tree/MODULES/XTVSer/Series_Phase3/inc
 * pvr2 and new bdom merge
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/18/03    Time: 2:48p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_NewbDOM/XTVSer/Series/inc
 * merge with pvr2 and bug fixes
 * 
 * *****************  Version 6  *****************
 * User: Mkraus       Date: 3/05/03    Time: 5:20p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE_SeriesLink/xtvser/Series/inc
 * PVR2-added space at end of file
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 8/07/02    Time: 5:56p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * changed locator size to 11 (base 64)
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 7/25/02    Time: 11:35a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * charToHexa and str functions work as utils
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 7/07/02    Time: 2:22p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/PC_OpenTV_SeriesLink/XTVSer/Series/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 6:14p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/inc
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Admin        Date: 5/20/02    Time: 5:56p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:41p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 5:28p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:58p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/xvod/INC
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:41p
 * Created in $/XVOD/inc
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 5/20/02    Time: 4:33p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * new enviroment:
 * seq and evbook replace cmanager
 * only xpcl digi
 * no event info
 * one client to crid resolver
 * 
 * *****************  Version 1  *****************
 * User: Mkraus       Date: 5/19/02    Time: 1:16p
 * Created in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/XVOD/inc
 * xvod-series engine
 * 
 * *****************  Version 4  *****************
 * User: Mkraus       Date: 5/08/02    Time: 6:01p
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * expiration attribute to expirydate
 * 
 * *****************  Version 3  *****************
 * User: Mkraus       Date: 5/05/02    Time: 9:26a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * changed SeriesID attribute
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 4/28/02    Time: 9:28a
 * Updated in $/XTV/XTV_1_0/Environment/PC/pers_psc_otv/pers/inc
 * criddoc replace series doc as crid document parser
*/

#ifndef CRIDDOC_H
#define CRIDDOC_H

/*=====================================
DTD From Series Document
======================================*/
/*
This file analyze the DTD below:
==============================================
<?xml version='1.0' encoding='UTF-8'?>
<!-- DTD for CRID resolution process for BSkyB series linking -->

<!-- (c) February 2002 NDS -->
<!-- Author: Ian Bastable -->

<!-- Issue: Draft 0.00 -->

<!ELEMENT SeriesData ( SeriesModule )* >

<!ELEMENT SeriesModule ( SeriesContainer? ) >
<!ATTLIST SeriesModule
	MaxTitle CDATA #IMPLIED
>

<!ELEMENT SeriesContainer ( Series )* >

<!ELEMENT Series ( Series | Event | EventRef | SeriesDescription )* >
<!ATTLIST Series
	ID ID #REQUIRED
	Si_service_key CDATA #REQUIRED
	GenreSubGenre CDATA #IMPLIED
	ParentalRating CDATA #IMPLIED
	Flags CDATA #IMPLIED
	Count CDATA #IMPLIED
	FECM_ID CDATA #IMPLIED
	Lang CDATA #IMPLIED
	Title CDATA #REQUIRED
	SubTitle CDATA #IMPLIED
	Decsription CDATA #IMPLIED
	MarketingMsg CDATA #IMPLIED
>

<!-- First locator in locators is the default -->
<!ELEMENT Event EMPTY >
<!ATTLIST Event
	ID ID #IMPLIED
	Number CDATA #IMPLIED
	Locators CDATA #REQUIRED
>

<!ELEMENT EventRef EMPTY >
<!ATTLIST EventRef
	Number CDATA #IMPLIED
	DefaultLocator CDATA #REQUIRED
	EventID IDREF #REQUIRED
>

<!ELEMENT SeriesDescription EMPTY >
<!ATTLIST SeriesDescription
	Lang CDATA #REQUIRED
	Title CDATA #REQUIRED
	SubTitle CDATA #IMPLIED
	Decsription CDATA #IMPLIED
	MarketingMsg CDATA #IMPLIED
>
*/
/*=====================================
DTD DEFINES OF TAGS AND ATTRIBUTES
======================================*/
/*series data:root*/
#define SERIES_DATA_TAG     "SeriesData"
/*series module:children of series data*/
#define SERIES_MODULE_TAG   "SeriesModule"

#define MAX_SERIES_ID_ATT	"MaxSeriesID"
#define MAX_SERIES_ID_ATT_SIZE	16
/*series container:children of series module*/
#define CONTAIN_TAG			"SeriesContainer"
/*series: children of series container*/
#define SERIES_TAG			"Series"

#define SER_ID_ATT			"SeriesID"
#define	SER_ID_ATT_SIZE		16
#define EXPIRY_ATT			"ExpiryDate"
#define EXPIRY_ATT_SIZE		5
#define CH_KEY_ATT			"Si_service_key"
#define CH_KEY_ATT_SIZE		9
#define GENRE_ATT			"GenreSubGenre"
#define GENRE_ATT_SIZE		3
#define PARENTAL_ATT		"ParentalRating"
#define PARENTAL_ATT_SIZE	2
#define FLAGS_ATT			"Flags"
#define FLAGS_ATT_SIZE		2
#define COUNT_ATT			"Count"
#define COUNT_ATT_SIZE		9
#define LANG_ATT			"Lang"
#define LANG_ATT_SIZE		4
#define TITLE_ATT			"Title"
#define TITLE_ATT_SIZE		(MW_MAX_EVENT_NAME)
#define SUBTITLE_ATT		"SubTitle"
#define SUBTITLE_ATT_SIZE	(MW_MAX_EVENT_NAME)
#define DESC_ATT			"Description"
#define DESC_ATT_SIZE		(MW_MAX_EVENT_SYNOPSIS)
#define MARKET_ATT			"MarketingMsg"
#define MARKET_ATT_SIZE		(MW_MAX_EVENT_SYNOPSIS)
/*event: children of series*/
#define EVENT_TAG			"Event"

#define EV_ID_ATT			"ID"
#define	EV_ID_ATT_SIZE		16
#define NUMBER_ATT			"Number"
#define NUMBER_ATT_SIZE		9

#define LOCATOR_SIZE		11	/*base 64 locators*/
#define LOCATOR_SIZE_BINARY  8	/*XUSHORT+XUSHORT+(2 *XUSHORT)*/
#define MAX_LOCATORS		2
#define LOCATORS_ATT		"Locators"
#define LOCATORS_ATT_SIZE	((LOCATOR_SIZE*MAX_LOCATORS)+1)

/*event ref:children of series, point to event*/
#define EVENTREF_TAG			"EventRef"

#define DEF_LOCATOR_ATT			"DefaultLocator"
#define DEF_LOCATOR_ATT_SIZE	(64+1)
#define EVREF_ID_ATT			"EventID"
#define EVREF_ID_ATT_SIZE		9

/*series description:children of series for multi lang*/
#define SERIES_DESC_TAG			"SeriesDescription"

/*series price:children of series for ppv events*/
#define SERIES_PRICE_TAG		"SeriesPrice"

#define CURRENCY_ATT			"CurrencyID"
#define	CURRENCY_ATT_SIZE		3
#define PRICE_ATT				"Price"
#define PRICE_ATT_SIZE			9


#define MAX_LOCATIONS	MAX_LOCATORS		/*max locations in locations string*/	

/*===========================================================================*/
PKGFUNC int CharToHexa (_in_ char c);
/*!<
  \Description: CONVERT CHAR TO HEXA VALUE
  \Parameters: 
      \- c : char
  \Returns: the value
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XUSHORT HexStrToXushort (_in_ XCHAR *str,_in_ XUSHORT offset);
/*!<
  \Description: convert hexa str to unsigned short
  \Parameters: 
      \- str : string
      \- offset : offset from which str needs to be converted
  \Returns: the result value
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XULONG HexStrToXulong (_in_ XCHAR *str,_in_ XUSHORT offset);
/*!<
  \Description: convert hexa str to unsigned long
  \Parameters: 
      \- str : string
      \- offset : offset from which str needs to be converted
  \Returns: the result value
\*===========================================================================*/

/*=================================
functions
==================================*/


/*===========================================================================*/
PKGFUNC XSTATUS CRIDDOC_EventLocations (_in_ XCRID_CONTEXT  *context,	/*the document context*/
								_in_ XCRID_NODE *node ,				/*the event node*/
								_out_ XLOCATION list [MAX_LOCATIONS],/*locators*/
								_out_ XULONG *pNum						/*size*/
								);
/*!<
  \Description: get the locators of a crid node
  \Parameters: 
      \- context : the bdom context
      \- node : node of crid currentlly being resolved
      \- list :list of locators 
      \- pNum : num of locators in list
  \Returns: 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CRIDDOC_GetExpiration (_in_ XCRID_CONTEXT  *context,	/*the document context*/
								_in_ XCRID_NODE *node,
								_out_ XTIME *pTime );
/*!<
  \Description: returns the expiration time for a crid node
  \Parameters: 
      \- context : the bdom context
      \- node : node of crid currentlly being resolved
       \- pTime : the expiration time
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/

PUBFUNC XSTATUS CRIDDOC_GetID  (_in_ XCRID_CONTEXT *context,
							   _in_ XCRID_NODE *node,
							   _out_ XCRID_ID *pCrid);
/*!<
  \Description: returns the id for a crid node
  \Parameters: 
      \- context : the bdom context
      \- node : node of crid currentlly being resolved
      \- pCrid : the crid id
  \Returns: 
\*===========================================================================*/



#endif

