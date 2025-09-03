/***************************************************************************
*     Copyright (c) 2005-2007, Broadcom Corporation
*     All Rights Reserved
*     Confidential Property of Broadcom Corporation
*
*  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*
* $brcm_Workfile: simple_av.h $
* $brcm_Revision: cnovak_97454_NDS_HDI4/2 $
* $brcm_Date: 9/24/07 12:12p $
*
* Module Description: 
*
* Revision History:
*
* $brcm_Log: /HDI/Hdi_4/test/simple_av/simple_av.h $ 
* 
* cnovak_97454_NDS_HDI4/2   9/24/07 12:12p cnovak
* CSP114980: Check point. Initial HDI 4 development.
* 
* cnovak_97454_NDS_HDI4/1   9/17/07 6:19p cnovak
* CSP114793:
* 
* 97401_NDS_HDI42_Integration/cnovak_97401_NDS_HDI42/1   6/5/06 3:14p cnovak
* Fix compiler warning
* 
* 97401_NDS_HDI42_Integration/1   5/11/06 3:56p cnovak
* Port 7038 test_ca to 7401 simple_av
* 
* 
***************************************************************************/

#ifndef SIMPLE_AV_H__
#define SIMPLE_AV_H__


#define MAX_VIDEO_SCALE		32768
#define MAX_INPUT_CONFIGS	50
#define ARRAY_SIZE(x)		(sizeof(x) / sizeof(x[0]))



typedef void *CHANNEL_T;

typedef struct INPUT_Config_t {
	DEVICE_NO			demux_device;
	RF_FRONT_ENDS		eFrontEnd;
	XCONNECTION			xconnection;
	PRODUCER_DEV_TYPE	prod_type;
	DEVICE_NO			prod_device;
	CHANNEL_T			channelInfo;
	char* 				description;
	int vpid;
	int pcrpid;
	int apid;
	int videoType;   // ESD_VIDEO, ESD_VIDEO_HD, or ESD_VIDEO_MPEG4
	int audioType;   // ESD_AUDIO (MPEG), ESD_AUDIO_AC3, ESD_AUDIO_DOLBY_PLUS, or ESD_AUDIO_MPEG4 (AAC)
	bool captureCwps;
	void (*interactive)(struct INPUT_Config_t *p);
} INPUT_Config;


/* Structure to hold the system configuration. Turns out we need to 
   keep track of more information than just the Demux configuration 

   We only have 1 decode device (consumer device), but multiple
   inputs, or producers.

   If I'm wrong and we end up having multiple consumers, we'll tweak
   the structures again.
*/
typedef struct SYSTEM_Config_t {
	INPUT_Config        inputConfig[MAX_INPUT_CONFIGS];
	int                 activeInput;
	int                 numInputs;
	CONSUMER_DEV_TYPE   cons_type;
	DEVICE_NO           cons_device;
} SYSTEM_Config;



#endif
