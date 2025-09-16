/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Define component ids to be used for debug and other purposes
\*****************************************************************************/

#ifndef _XTVSER_COMP_IDS_H_
#define _XTVSER_COMP_IDS_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/

#define _COMP_ID_NULL 			(0)    /*!< @brief   No component. */

#define _COMP_ID_RANGE_XTV_START (1)    /*!< @brief  Start range of ids for XTV components. */
#define _COMP_ID_RANGE_XTV_END (45)     /*!< @brief  End range of ids for XTV components. */
#define _COMP_ID_RANGE_MW_START (46)  /*!< @brief  Start range of ids for MW components. */
#define _COMP_ID_RANGE_MW_END (60)     /*!< @brief  End range of ids for MW components. */

#define _COMP_ID_XTVFS 			(1)
#define _COMP_ID_MDI 			(2)
#define _COMP_ID_XUTILS 		(3)
#define _COMP_ID_XDB   			(4)
#define _COMP_ID_XDEBUG   		(6)
#define _COMP_ID_MEDIASTREAMER 	(7)
#define _COMP_ID_RASP		 	(9)
#define _COMP_ID_XOSGLUE	 	(10)
#define _COMP_ID_XPVR       	(12)
#define _COMP_ID_XSETUP     	(13)
#define _COMP_ID_BDOM		 	(14)
#define _COMP_ID_XCATALOG   	(15)
#define _COMP_ID_BGTASK		   	(16)
#define _COMP_ID_XRCM			(17)
#define _COMP_ID_CRIDRES 		(18)
#define _COMP_ID_XRIPC			(21)
#define _COMP_ID_XRIPC_BRIDGE	(22)
#define _COMP_ID_DEVICEMAN 		(23)
#define _COMP_ID_XCLIENT 		(25)
#define _COMP_ID_BRIDGE 		(32)
#define _COMP_ID_IMPEXP 		(33)
#define _COMP_ID_FT		 		(34)
#define _COMP_ID_SQLITE	 		(35)
#define _COMP_ID_PDB	 		(36)
#define _COMP_ID_PDLM	 		(38)
#define _COMP_ID_PDM	 		(39)
#define _COMP_ID_REMBOOK 		(40)
#define _COMP_ID_SERIES 		(41)
#define _COMP_ID_XINIT	 		(42)
#define _COMP_ID_XPSCHED 		(43)
#define _COMP_ID_XPUSH	 		(44)
#define _COMP_ID_XSEG	 		(45)

#define _COMP_ID_OCP 			(46)
#define _COMP_ID_MLC  	 		(50)
#define _COMP_ID_XCS	 		(52)
#define _COMP_ID_IP 			(53)

#define _COMP_ID_VERIFIER 		(61)
#define _COMP_ID_MSP	 		(62)
#define _COMP_ID_CTM 			(63)

#define _COMP_ID_RESERVED_1      	(5)  	/*!< @brief   reserved for legacy define - _XINFO_MODULE. */
#define _COMP_ID_RESERVED_2       	(8)  	/*!< @brief   reserved for legacy define - _TREC_MODULE. */
#define _COMP_ID_RESERVED_3       	(11)  	/*!< @brief   reserved for legacy define - _PSCMAIN_MODULE. */
#define _COMP_ID_RESERVED_4       	(19)  	/*!< @brief   reserved for legacy define -  _PSC_MODULE and _XSEMS_MODULE */
#define _COMP_ID_RESERVED_5       	(20)  	/*!< @brief   reserved for legacy define -  _XCA_MODULE */
#define _COMP_ID_RESERVED_6       	(24)  	/*!< @brief   reserved for legacy define -  PPVMAN_MODULE */
#define _COMP_ID_RESERVED_8       	(26)  	/*!< @brief   reserved for legacy define -  _XQUOTA_MODULE */
#define _COMP_ID_RESERVED_9       	(27)  	/*!< @brief   reserved for legacy define -  _CACONVERT_MODULE */
#define _COMP_ID_RESERVED_10       	(28)  	/*!< @brief   reserved for legacy define -  RECORD_MODULE */
#define _COMP_ID_RESERVED_11       	(29)  	/*!< @brief   reserved for legacy define -  PLAY_MODULE */
#define _COMP_ID_RESERVED_12       	(30)  	/*!< @brief   reserved for legacy define -  RB_MODULE */
#define _COMP_ID_RESERVED_13       	(31)  	/*!< @brief   reserved for legacy define -  _XKEYWORDS_MODULE */
#define _COMP_ID_RESERVED_14       	(37)  	/*!< @brief   reserved for legacy define -  _APPFUNC_MODULE */
#define _COMP_ID_RESERVED_15       	(45)  	/*!< @brief   reserved for legacy define -  _SEMS_MODULE */
#define _COMP_ID_RESERVED_16       	(47)  	/*!< @brief   reserved for legacy define -  _XLEDDRV_MODULE */
#define _COMP_ID_RESERVED_17       	(48)  	/*!< @brief   reserved for legacy define -  _XSI_WL_MODULE */
#define _COMP_ID_RESERVED_18       	(49)  	/*!< @brief   reserved for legacy define -  PSC_RCM_MODULE */
#define _COMP_ID_RESERVED_19       	(51)  	/*!< @brief   reserved for legacy define -  _XSERIES_MODULE */
#define _COMP_ID_RESERVED_20       	(77)  	/*!< @brief   reserved for legacy define -  _XCA_PURCHASE_MODULE */
#define _COMP_ID_RESERVED_21       	(101)  	/*!< @brief   reserved for legacy define -  _SEQ_MODULE and _XPUSHSEQ_MODULE */
#define _COMP_ID_RESERVED_22       	(64)  	/*!< @brief   reserved for legacy define -  LIVE_MODULE */
#define _COMP_ID_XTAG				(102)

#define _COMP_ID_PLC				(105)
#define _COMP_ID_PLG				(106)
#define _COMP_ID_SD					(107)
#define _COMP_ID_PLE				(108)

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _XTVSER_COMP_IDS_H_ */

