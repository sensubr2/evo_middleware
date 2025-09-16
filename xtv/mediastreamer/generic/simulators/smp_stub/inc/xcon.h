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
 * @file   xcon.h
 * @author Ariel Zentner
 * @date   Tue Jan 16 16:39:24 2007
 * 
 * @brief  xcon manager
 * 
 * 
 */
#ifndef _XCON_H_
#define _XCON_H_

/* #include "xtvtypes.h" */
#include <stdint.h>
#include "pmt.h"

#define INVALID_XCON_HANDLE 0

/**
 * @brief xcon types
 */
typedef enum _XCON_TYPE
{
    E_XCON_TYPE_INVALID=0,        /*!< @brief invalid value */
    E_XCON_TYPE_LOCAL_LIVE,      /*!< @brief live from tuner */
    E_XCON_TYPE_IP_VOD_PLAYBACK, /*!< @brief IP unicast, with VOD trick-modes */
    E_XCON_TYPE_LOCAL_PLAYBACK,	 /*!< @brief playback from disk */
    E_XCON_TYPE_LOCAL_RECORD,    /*!< @brief record from tuner to disk */
    E_XCON_TYPE_DISK_COPY,       /*!< @brief copy file from disk to disk */
    E_XCON_TYPE_LAST	         /*!< @brief last value */
} XCON_TYPE;

/**
 * @brief xcon object
 */
typedef struct _XCON
{
    XCON_TYPE           type;           /*!< @brief type of this xconnection */
    uint32_t 		id;	        /*!< @brief unique xcon id */
    TEST_PMT_DATA 	pmt;	        /*!< @brief this xcons pmt */
    uint32_t 		demux_instance;	/*!< @brief instance of demux used by
					  this xcon */
} XCON;

/* /\**  */
/*  * @brief adds the given xcon to the xcon list, and initializes it */
/*  * This functions assigns a new unique id to the xcon */
/*  *  */
/*  * @param[out] p_xcon pointer to the xcon to construct */
/*  * */
/*  * @return pointer to the constructed xcon, of NULL if failed. */
/*  *\/ */
/* XCON *XCON_Construct(XCON *p_xcon); */


/**
 * @brief allocates (malloc) new xcon and adds it to the xcon list
 * This functions assigns a new unique id to the xcon
 *
 * @param[in] xcon_type xcon type
 *
 * @return new xcon id, or 0 if fails
 */
uint32_t XCON_New(XCON_TYPE xcon_type);

/** 
 * @brief remove the xcon from list of xcons and free allocated memory
 * 
 * @param[in] id xcon id (handle)
 */
void XCON_Free(uint32_t id);

/** 
 * @brief get xcon type
 * 
 * @param[in] id xcon id (handle)
 * 
 * @return type of xconnection
 */
XCON_TYPE XCON_GetType(uint32_t id);

/** 
 * @brief set pmt for this xcon
 * 
 * @param[in] id xcon id (handle)
 * @param[in] p_pmt
 */
void XCON_SetPmt(uint32_t id, const TEST_PMT_DATA *p_pmt);

/** 
 * @brief get pointer to this xcons pmt
 * 
 * @param[in] id xcon id (handle)
 * 
 * @return pointer to pmt 
 */
const TEST_PMT_DATA *XCON_GetPmt(uint32_t id);

/** 
 * @brief sets the demux instance (which /dev/nds/demux? is used)
 * 
 * @param[in] id xcon id (handle)
 * @param[in] instance 
 */
void XCON_SetDemuxInstance(uint32_t id, int instance);

/** 
 * @brief get demux instance
 * 
 * @param[in] id xcon id (handle)
 * 
 * @return 
 */
uint32_t XCON_GetDemuxInstance(uint32_t id);

#endif /* _XCON_H_ */
