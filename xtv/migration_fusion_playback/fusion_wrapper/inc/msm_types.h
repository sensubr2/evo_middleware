/*
  Copyright (c) NDS Limited 2009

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
 * @brief Media Streaming Management (MSM) - Speed Position Control Interface
 *
 * This Interface allows clients of Media Streaming Management (MSM) to control
 * the speed and position of the connection and be informed of the current
 * position and progress
 *
 *
 */

#ifndef MSM_TYPES_H_
#define MSM_TYPES_H_

#include "nds/xstd.h"
#include "systemtime.h"

/******************************************************************************/


/** @brief Reference point */
typedef enum MSM_REF_POINT_TAG
{
    MSM_REF_POINT_UNDEF = 0,		/*!< @brief uninitialized relative value */
    MSM_REF_POINT_VSTART, 			/*!< @brief relative to the vstart */
    MSM_REF_POINT_VEND,				/*!< @brief relative to the vend */
    MSM_REF_POINT_VORIGIN,			/*!< @brief relative to the vorigin */
    MSM_REF_POINT_LIVE,				/*!< @brief relative to the live recording. This value can only be negative */
    MSM_REF_POINT_POSITION,		    /*!< @brief absolute position */
    MSM_REF_POINT_CURRENT,  	    /*!< @brief current playback position */
    MSM_REF_POINT_VFLIST_START,     /*!< @brief relative to the v-file list start */
    MSM_REF_POINT_VFLIST_END,       /*!< @brief relative to the v-file list end */
    MSM_REF_POINT_LAST				/*!< @brief Last value (don't use it)*/
} MSM_REF_POINT;

#define     MSM_UNIT_INVALID				0x00000000U	/*!< @brief invalid value (don't use it) */
#define     MSM_UNIT_V_OFFSET				0x00000001U  /*!< @brief Offset from v-file in milliseconds (according to reference point) */
#define     MSM_UNIT_ABS_POSITION			0x00000002U  /*!< @brief Absolute position in milliseconds */
#define     MSM_UNIT_UTC					0x00000004U  /*!< @brief Absolute time in UTC */
#define 	MSM_UNIT_ABS_BYTES				0x00000008U  /*!< @brief Absolute position in bytes */
#define		MSM_UNIT_VFLIST_OFFSET          0x00000010U  /*!< @brief Offset from v-file list in milliseconds (according to reference point) */
#define		MSM_UNIT_VFLIST_ABS_POSITION    0x00000020U  /*!< @brief v-file list absolute position in milliseconds */
#define		MSM_UNIT_VFLIST_ABS_BYTES		0x00000040U  /*!< @brief v-file list absolute position in bytes */
#define     MSM_UNIT_LAST					0x000000FFU  /*!< @brief Last value (don't use it)*/


/**
 * @brief Bit mask of one or more values of MSM_UNIT
 */
typedef uint32_t MSM_UNIT;
typedef MSM_UNIT MSM_UNITS; 

/** @brief Vfile time units 
*/
typedef struct MSM_VFILE_POSITION_TAG
{
	MSM_REF_POINT relative_to; /*!< The relative position to which Offset relates. */
	xint64_t      offset; /*!< The offset in  milli seconds within the VFile, relative to relative_to origin. */
} MSM_VFILE_POSITION;

/**
 * @brief The data of the position event
 */
typedef struct MSM_POSITION_TAG
{
    MSM_VFILE_POSITION		 vfile_offset_msec; /*!< @brief offset in milli seconds in the vfile */
	xint64_t			 abs_position_msec;	/*!< @brief Absolute position */
	SYSTEMTIME_TIMEDATE	 utc;				/*!< @brief Absolute time */
	xint64_t			 abs_bytes;			/*!< @brief Absolute position in bytes */
} MSM_POSITION;

/** @}
  * End of group belonging
  */


#endif

