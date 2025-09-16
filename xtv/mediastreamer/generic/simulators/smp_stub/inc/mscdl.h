/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/**
 * 
 * @file   mscdl.h
 * @author Ariel Zentner
 * @date   Tue Jan 16 16:55:13 2007
 * 
 * @brief  
 * 
 * 
 */
#ifndef _MSCDL_H_
#define _MSCDL_H_


/** 
 * @brief initialize simulator devices and proxy
 * 
 * 
 * @return 0 on success, -1 on failure
 */
int InitDevices(void);

/** 
 * @brief terminate simulator devices and proxy
 * 
 * 
 * @return 0 on success, -1 on failure
 */
int TermDevices(void);

/** 
 * @brief tuning devices used both for live and record
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int openAndConfigureTuningDevices(int xcon);

/** 
 * @brief close tuning devices
 * 
 * @param xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int closeTuningDevices(int xcon);


/* functions for Live streaming */
/* -----------------------------*/

/** 
 * @brief open live devices (besides tuning devices)
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int openLiveDevices(int xcon);

/** 
 * @brief start streaming of live chain
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int attachConfigureAndStartLiveDevices(int  xcon);
/** 
 * @brief close live devices
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int closeLiveDevices(int xcon);


/* functions for Record streaming */
/* -------------------------------*/

/** 
 * @brief open recording devices (besides the tuning devices)
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int openRecordDevices(int xcon);

/** 
 * @brief attach and configure record devices (after MS_PREPARED)
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int attachAndConfigureRecordDevices(int xcon);
/** 
 * @brief close record devices
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int closeRecordDevices(int xcon);



/* functions for Playback streaming */
/* ---------------------------------*/

/** 
 * @brief open display devices for playback
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int openDisplayDevices(int xcon);

/** 
 * @brief attach and configure playback devices (after MS_PREPARED)
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int attachAndConfigurePlaybackDevices(int  xcon);


/** 
 * @brief close playback devices
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int closePlaybackDevices(int xcon);

/* functions for client streaming */
/* ---------------------------------*/

/** 
 * @brief open ip devices for client
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int openClientDevices(int xcon);

/** 
 * @brief attach and configure client devices (after MS_PREPARED)
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int attachAndConfigureClientDevices(int  xcon);


/** 
 * @brief close client devices
 * 
 * @param[in] xcon xcon id
 * 
 * @return 0 on success, -1 on failure
 */
int closeClientDevices(int xcon);

#endif /* _MSCDL_H_ */
