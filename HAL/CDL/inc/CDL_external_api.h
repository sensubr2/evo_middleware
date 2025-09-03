/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  XtvLite level interface is an adaptation layer for NDS XTV system drivers testing.
  It provides a simple complication-free interface to the play/record drivers.
  and should be implemented by the platform manufacturer.

  Created by Nethanel Layosh May 2005
  ===========================================================================
\*****************************************************************************/
#ifndef _NDS_CDL_EXTERNAL_H_
#define _NDS_CDL_EXTERNAL_H_


#include "pmt.h"

typedef enum E_CDL_CON_TYPE_TAG
{
	E_CDL_CON_TYPE_NOT_VALID =-1,
	E_CDL_CON_TYPE_LIVE =0,
	E_CDL_CON_TYPE_RECORD,
	E_CDL_CON_TYPE_PLAYBACK,
	E_CDL_CON_TYPE_PLAYIP
}E_CDL_CON_TYPE;

typedef struct CDL_TUNER_PARAM_TAG
{
	int lnb_band;
	int lnb_polarity;
	int Fec;
	int Modulation;
	int Inversion;
	int RollOff;
	int Transport;
	unsigned long Frequency;
	unsigned long SymbolRate;

}CDL_TUNER_PARAM;

/** 
 * @brief initialize devices table and connection
 * 
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_DM_Init();


/** 
 * @brief Alocate devices for different connections and returning a handle for the connection
 * 
 * @param[in] connection_type - the connection type e.g live, record, playback
 * @param[in] scrambled - is the connection scrambled or clear
 * @param[out] connection_handle - the connection handle
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_Resolve_connection(int connection_type, int scrambled, int* connection_handle);


/** 
 * @brief open the devices of the handle connection
 * 
 * @param[in] connection_handle - connection handle
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_OpenDevices(int connection_handle);


/** 
 * @brief tuning devices used both for live and record
 * 
 * @param[in] connection_handle - connection handle
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_setupTuner(int connection_handle);

#if 0
/** 
 * @brief set parameters into devices
 * 
 * @param[in] connection_handle - the connection handle
 * @param[in] device_type - the device type in the connection
 * @param[in] param - the parameter to insert {HANDLE}
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_SetParam(int connection_handle, int device_type,void* param);
#endif

/** 
 * @brief initial the proxy
 * 
 * @return 0 on success, -1 on failure
 */
 int CDL_proxy_init();


/** 
 * @brief attach and configure the devices in the connection
 * 
 * @param[in] connection_handle - connection handle
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_attachAndConfigure (int connection_handle);


/** 
 * @brief use to change the the allocation device in the connection
 * 
 * @param[in] connection_handle - connection handle
 * @param[in] DeviceType - the required device to override
 * @param[in] id - the required id of the device
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_Override_ConDevice(int connection_handle, int DeviceType, int id);


/** 
 * @brief close the devices
 * 
 * @param[in] connection_handle - connection handle
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_CloseDevices(int connection_handle);


/** 
 * @brief terminate the connection
 * 
 * @param[in] connection_handle - connection handle
 * 
 * @return 0 on success, -1 on failure
 */
int CDL_Terminate_connection(int connection_handle);



/************************************* HARD CODED PARAMETERS ******************************/


/** 
 * @brief set pmt for this connection
 * 
 * @param[in] CDL_MediaConnection - connection handle
 * @param[in] p_pmt - pointer to pmt struct
 * 
 * @return void
 */
void CDL_SetPmt(int  CDL_MediaConnection, const TEST_PMT_DATA *p_pmt);


/** 
 * @brief get current pmt for this connection
 * 
 * @param[in] CDL_MediaConnection - connection handle
 * 
 * @return pointer to pmt struct or NULL if not found
 */
TEST_PMT_DATA *CDL_GetPmt(int  CDL_MediaConnection);


/** 
 * @brief terminate the connection
 * 
 * @param[in] CDL_MediaConnection - connection handle
 * @param[in] p_pmt - pmt table
 * 
 * @return void
 */
void CDL_setpids(int CDL_MediaConnection, const TEST_PMT_DATA *p_pmt);
 
/** 
 * @brief terminate the connection
 * 
 * @param[in] CDL_MediaConnection - connection handle
 * @param[in] p_pmt - pmt table
 * 
 * @return void
 */
void CDL_setvideoaudio(int CDL_MediaConnection, const TEST_PMT_DATA *p_pmt);

/** 
 * @brief terminate the connection
 *  
 * @param[in] CDL_MediaConnection - connection handle
 * @param[in] tuner_param - tuner param struct 
 * 
 * @return void
 */
void CDL_settuner(int CDL_MediaConnection, CDL_TUNER_PARAM tuner_param);

/** 
 * @brief terminate the connection
 * 
 * @param[in] CDL_MediaConnection - connection handle
 * 
 * @return void
 */
void CDL_setproxy_videoaudio (int CDL_MediaConnection);

/** 
 * @brief terminate the connection
 * 
 * @param[in] CDL_MediaConnection - connection handle
 * 
 * @return void
 */
void CDL_setproxy_remux (int connection_handle);


#endif /* _NDS_CDL_EXTERNAL_H_ */



