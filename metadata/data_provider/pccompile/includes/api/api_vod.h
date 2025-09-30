/*****************************************************************************
*  Copyright (c) 2002-2003 : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : Vod
*  File Name           : api_vod.h
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Header file for the API side of the Video on Demand
*                      : module.
*
*					   : Calls into the VOD engine are asynchronous - and are
*					   : actioned within the iEngine task context. Return
*					   : notifications occur as APP Events.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   kings  $$Date:   May 16 2003 14:13:12  $
*
******************************************************************************/ 

#ifndef __api_vod_h__
#define __api_vod_h__

/*! \file api_vod.h
 *  
 * \brief API for Video on Demand(VOD) module.
 *   Calls into the VOD engine are asynchronous - and are actioned within the iEngine
 *   task context. Return notifications occur as APP Events
 */

/**************
 *  Defines         *
 **************/

/*! \ingroup api_vod_defines 
 * @{
 */
/*!< \brief  endsession reason codes - mapped into vod_vod.h */
#define VOD_END_TUNING_ERROR		(0x01)	/*!< tuning error. */
#define VOD_END_TRICK_MODE_ERROR	(0x02)	/*!< Trick Mode connection error. */
#define VOD_END_POSITION_ERROR		(0x03)	/*!< invalid position error. */
#define VOD_END_USER				(0x04)	/*!< user request. */
#define VOD_END_APP_EXIT			(0x05)	/*!< settop request (i.e. app suspend or quit request). */
#define VOD_END_UNKNOWN				(0x10)	/*!< undefined error. */

/* Internal Status codes as used for the internal error message.
   These are a duplicate of the codes vound in vod_vod.h, and are only passed
   to the onInternalError handler of the VOD object. */

#define		VOD_STATUS_OK					(0x0000)
                                     /*!< Video on demand(VOD) status is ok */
#define		VOD_STATUS_INVALID_PARAMETER	(0x0001)
                 /*!< Invalid parameter supplied as Video on demand(VOD) status */
#define		VOD_STATUS_ERROR				(0x0002)
                                     /*!<Error in status */
#define		VOD_STATUS_NOT_SUPPORTED		(0x0003)
                              /*!< Video on demand(VOD) status not supported */
#define		VOD_STATUS_NOT_CONFIGURED		(0x0004)
                              /*!< Video on demand(VOD) status not configured */
#define		VOD_STATUS_NOT_ACTIVE			(0x0005)
                                   /*!< Video on demand(VOD) status inactive*/

/* Special position flags (mapped onto VOD_POSITION_xxx equivilants 
   in vod_vod.h */

#define		LSC_POSITION_NOW				(0x80000000)
               /*!< Present Lightweight Stream Control(LSC) position*/
#define		LSC_POSITION_END				(0x7FFFFFFF)
                                             /*!< Final Position*/

/* Stream Mode Types ( mapped onto VOD_xxx equiv. in vod_vod.h */
 
#define		LSC_MODE_OPEN						(0x00)
                  /*!< Lightweight Stream Control(LSC) in open mode */
#define		LSC_MODE_PAUSE						(0x01)
                                               /*!< Pause state */
#define		LSC_MODE_SEARCH_TRANSPORT			(0x02)
                                         /*!< Search in transport */
#define		LSC_MODE_TRANSPORT					(0x03)
                                            /*!< Transport mode */
#define		LSC_MODE_TRANSPORT_PAUSE			(0x04)
                                     /*!< Pause while in transport */
#define		LSC_MODE_SEARCH_TRANSPORT_PAUSE		(0x05)
                                     /*!<Search in transport mode */
#define		LSC_MODE_PAUSE_SEARCH_TRANSPORT		(0x06)
                               /*!< PAuse search in transport mode */
#define		LSC_MODE_END_OF_STREAM				(0x07)
                                             /*!< End of stream */

/* Stream Error Codes - defined by Pegasus Lightweight Stream Control(LSC) */

#define		LSC_BAD_REQUEST						(0x10)
                                       /*!< Bad request of stream */
#define		LSC_BAD_STREAM						(0x11)
                                               /*!< Bad stream */
#define		LSC_WRONG_STATE						(0x12)
                                              /*!< Wrong state  */
#define		LSC_UNKNOWN							(0x13)
                                          /*!< Unknown stream */
#define		LSC_NO_PERMISSION					(0x14)
                                       /*!<Permission not allowed */
#define		LSC_BAD_PARAM						(0x15)
                                         /*!<Invalid parameters */
#define		LSC_NO_IMPLEMENT					(0x16)
                                          /*!< not implemented */
#define		LSC_NO_MEMORY						(0x17)
                                       /*!< Insufficient memory */
#define		LSC_IMP_LIMIT						(0x18)
                                          /*!< Important limit */
#define		LSC_TRANSIENT						(0x19)
                                         /*!< Transient stream  */
#define		LSC_NO_RESOURCES					(0x1a)
                                      /*!< unavailability of resources */
#define		LSC_SERVER_ERROR					(0x20)
                                         /*!< Error in stream server*/
#define		LSC_SERVER_FAILURE					(0x21)
                                        /*!< Failure of stream server */
#define		LSC_BAD_SCALE						(0x30)
                                            /*!< Scale not proper */
#define		LSC_BAD_START						(0x31)  
                                         /*!< Start not appropriate */
#define		LSC_BAD_STOP						(0x32)
                                             /*!< Stop not proper */
#define		LSC_MPEG_DELIVERY					(0x40)
                 /*!< Delivery of Motion Picture of Experts Group(MPEG) */
#define		AT_CURRENT_TIME						(0x90)
                                                /*!< Present time */
#define		TRICK_MODE_UNAVAILABLE				(0x91)
                                     /*!< Trick mode is not available */

#define	EV_VOD_ON_SESSION_START				(EV_VOD_BASE + 0x1001 )
  /*!< This event is received from the VOD subsystem when a session  has been created*/

#define	EV_VOD_ON_SESSION_END				(EV_VOD_BASE + 0x1002 )
    /*!< This event is received from the VOD subsystem when a session has been  closed*/

#define EV_VOD_ON_INTERNAL_ERROR			(EV_VOD_BASE + 0x1003 )
                    /*!<  This event is received from the VOD subsystem 
                                                when the calling of a VOD function failed immediately*/

#define EV_VOD_ON_SESSION_ERROR				(EV_VOD_BASE + 0x1004 )
                    /*!< This event is received from the VOD subsystem when a 
                                         session setup error occurs  */

#define EV_VOD_ON_STREAM_ERROR				(EV_VOD_BASE + 0x1005 )
                          /*!< This event is received from the VOD subsystem 
                                                                when a stream error occurs */

#define EV_VOD_ON_STREAM_SPEED_CHANGE		(EV_VOD_BASE + 0x1006 )
                /*!<This event is received from the VOD subsystem when the playback
                                      speed of an active stream has changed, either from an earlier
                                      application request,or a stream mode change */

#define EV_VOD_ON_STREAM_POSITION_CHANGE	(EV_VOD_BASE + 0x1007 )
                /*!< This event is received from the VOD subsystem when the playback
                                     position of an active stream has changed, either from an earlier
                                    application request,or a stream mode change, but not as a result
                                    of normal playback */

#define EV_VOD_ON_STREAM_MODE_CHANGE		(EV_VOD_BASE + 0x1008 )
                /*!< This event is received from the VOD subsystem when the stream 
                                      mode has changed, either from an earlier application request, or 
                                      the result of a stream state machine change  */
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup api_vod_typedefs 
 * @{
 */
/*! \brief   Status code returns for VOD_xxx calls.  */
typedef	USHORT	VOD_STATUS;

/*!\brief  Payload for the EV_VOD_ON_SESSION_START event */
typedef struct pl_vod_onsessionstart
{
	USHORT original_network_id;	/*!< Original network identifier of the sevice to be tuned */
	USHORT transport_stream_id;	/*!< Transport identifier of the stream */
	USHORT service_id;			/*!< Identifier for the service. */
} PL_VOD_ONSESSIONSTART;

/*!\brief  Payload for the EV_VOD_ON_INTERNAL_ERROR event */
typedef struct pl_vod_on_internal_error
{
	USHORT code;	/*!< VOD_STATUS_xxx code of the failed function. */
	UBYTE* string;	/*!< NULL terminated string identifying the failed function. */
} PL_VOD_ON_INTERNAL_ERROR;

/*!\brief  Payload for the EV_VOD_ON_SESSION_ERROR event */
typedef struct pl_vod_on_session_error
{
	USHORT code;	/*!< Failure code. */
	UBYTE* string;	/*!< Failure text. */
} PL_VOD_ON_SESSION_ERROR;

/*!\brief  Payload for the EV_VOD_ON_STREAM_ERROR event */
typedef struct pl_vod_on_stream_error
{
	USHORT code;	/*!< Failure code. */
	UBYTE* string;	/*!< Failure text. */
} PL_VOD_ON_STREAM_ERROR;

/*!\brief  Payload for the EV_VOD_ON_STREAM_SPEED_CHANGE event */
typedef struct pl_vod_onstreamspeedchange	
{
	SHORT speed_numerator;		/*!< New speed Numerator. */
	USHORT speed_denominator;	/*!< New speed Denominator. */
} PL_VOD_ONSTREAMSPEEDCHANGE;

/*!\brief  Payload for the EV_VOD_ON_STREAM_POSITION_CHANGE event */
typedef struct pl_vod_onstreampositionchange
{
	ULONG position;	/*!< New stream position. */
} PL_VOD_ONSTREAMPOSITIONCHANGE;

/*!\brief  Payload for the EV_VOD_ON_STREAM_MODE_CHANGE event */
typedef struct pl_vod_onstreammodechange
{
	UBYTE mode;	/*!< New Stream Mode as defined by the LSC_MODE_xxx constants. */
} PL_VOD_ONSTREAMMODECHANGE;
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup api_vod_functions 
 * @{
 */

/****************************************************************************
 *
 *  Function Name : APIVOD_Configure
 *
 ******************************************************************************/
/*!
 *  \brief              Called by the application to set the default parameters for network 
 *                        communication. This call should be done once, by the STB application, 
 *                        and prior to any other VOD work.  
 *
 *  \param[in]      *node_group_id                NULL terminated string containing the 
 *                                                           node group ID used by the STB.
 *  \param[in]      *client_id                         NULL terminated string containing the unique
 *                                                           STB client id - currently SmartCard ID.
 *  \param[in]      *current_language           Three byte array containing the ISO 
 *                                                           language id currently in use.
 *
 *  \return         STATUS                  
 *                     OK                                  if successful
  *                    ILLEGAL_PARAMETER       on bad param.
 *                     ILLEGAL_FEATURE            if VOD is not supported.
 *                     ERROR                            otherwise.
 *    
 ******************************************************************************/
extern STATUS APIVOD_Configure(UBYTE *node_group_id, UBYTE *client_id, 
							   ISO639 *current_language);

/****************************************************************************
 *
 *  Function Name : APIVOD_StartSession
 *
 ******************************************************************************/
/*!
 *  \brief        Called by the application to request setup of a VOD session.
 *
 *                  The asynchronous result of this call will be one of the 
 *                  known EV_VOD_xxx events.
 *
 *  \paarm[in]    session_parameters	A NULL terminated string of configuration 
 *							       parameters (meaning to be defined). Where
 *							       each parameter is seperated by a '#' character.
 *                                      
 *  
 *  \return        STATUS                      OK if request posted to VOD (iEngine)
 *                                                     ERROR otherwise.
 *    
 ******************************************************************************/

extern STATUS APIVOD_StartSession(UBYTE *session_parameters);

/****************************************************************************
 *
 *  Function Name : APIVOD_SetTuningParameters
 *
 ******************************************************************************/
/*!
 * \brief            Called before APIVOD_StartSession() to pass operator 
 *	 		  defined tuning parameters to the vod engine. The information
 *			  encoded here is used in conjunction with an MPEG triplet
 *			  from the VOD server to create a dummy-NIT, when a session
 *			  is being established.
 *
 *  \param[in]      tuning_parameters	A NULL terminated string of configuration parameters.
 *								         
 *  \return          STATUS              OK/ERROR.
 *    
 ******************************************************************************/

extern STATUS APIVOD_SetTuningParameters(UBYTE *tuning_parameters);

/****************************************************************************
 *
 *  Function Name : APIVOD_EndSession
 *
 ******************************************************************************/
/*!
 *  \brief        Called by the application to request shutdown of a VOD 
 *                  session.
 *
 *                  The asynchronous result of this call will be one of the 
 *                  known EV_VOD_xxx events.
 *
 *  \param[in]      reason			VOD_END_xxx constant.
 *  
 *  \return        STATUS              OK if request posted to VOD (iEngine)
 *                                             ERROR otherwise.
 *    
 ******************************************************************************/
extern STATUS APIVOD_EndSession(UBYTE reason);

/****************************************************************************
 *
 *  Function Name : APIVOD_GetStreamState
 *
 ******************************************************************************/
/*!
 *  \brief        Called by the application to request state of a session   stream.               
 *
 *                  This is a synchronous call.
 *
 *  \param[out]    valid	      Pointer to return result. Will receive 
 *                                      TRUE if there is an active stream and 
 *                                      the following values are set, if there 
 *                                      is no stream running, or some other 
 *                                      internal error, this result will be FALSE, 
 *                                      and the following values should be 
 *                                      considered invalid.
 *  \param[out]                   mode				Pointer to return result. Will receive 
 *                                                                          the current stream mode as defined by the 
 *                                                                          VOD_xxx constants.
 *  \param[out]                 position		        	Pointer to return result. Will receive 
 *                                                                           the current stream position.
 *  \param[out]                 speed_numerator		Pointer to return result. Will receive 
 *                                                                          the current stream speed numerator.
 *  \param[out]                 speed_denominator       	Pointer to return result. Will receive 
 *                                                                          the current stream speed denominator.
 *  \todo                           contents of valid
 *                                    contents of mode
 *                                    contents of position
 *                                    contents of speed_numerator
 *                                    contents of speed_denominator
 *                  
 *  \return                         STATUS                            OK on success.
 *                                                                            ERROR otherwise.
 *    
 ******************************************************************************/
extern STATUS APIVOD_GetStreamState(BOOLEAN *valid, UBYTE *mode, ULONG *position, 
									SHORT *speed_numerator, 
									USHORT *speed_denominator);

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamPause
 *
 ******************************************************************************/
/*!
 *  \brief         Called by the application to request an active stream be 
 *                  paused at a given point.
 *
 *                  The asynchronous result of this call will be one of the 
 *                  known EV_VOD_xxx events.
 *
 *  \param[in]      position          	A 32 bit value in milliseconds, where the stream
 *					        	will be halted.
 *                  
 *  \return           STATUS            OK if request posted to VOD (iEngine)
 *                                               ERROR otherwise.
 *    
 ******************************************************************************/
extern STATUS APIVOD_StreamPause(ULONG position);

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamResume
 ******************************************************************************/
/*!
 *  \brief       Called by the application to request an active stream be resumed.
 *
 *                  The asynchronous result of this call will be one of the 
 *                  known EV_VOD_xxx events.
 *
 *  \param[in]      position	                A 32 bit value in milliseconds, where 
 *                                                       the stream will start.
 *  \param[in]     speed_numerator	  A 16 bit signed value that represents 
 *                                                       the direction of playback (+ve), and 
 *                                                       the speed numerator.
 *  \param[in]    speed_denominator	  A 16 bit unsigned value that represents 
 *                                                       the denominator of the speed. The value 
 *                                                       0 (zero) is illegal here.
 *
 *  \return            STATUS                    OK if request posted to VOD (iEngine)
 *                                                       ERROR otherwise.
 *    
 ******************************************************************************/
extern STATUS APIVOD_StreamResume(ULONG position, SHORT speed_numerator, 
								  USHORT speed_denominator);

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamPlay
 ******************************************************************************/
/*!
 *  \brief           Called by the application to request an active stream be  played.
 *
 *                  The asynchronous result of this call will be one of the 
 *                  known EV_VOD_xxx events.
 *
 *  \param[in]     position_start		A 32 bit value in millseconds from 
 *	                                                 where playback will start.
 *  \param[in]     position_end		A 32 bit value in milliseconds where 
 *                                                     the stream shall end.
 *  \param[in]     speed_numerator	A 16 bit signed value that represents 
 *                                                     the direction of playback (+ve), and 
 *                                                     the speed numerator.
 *  \param[in]     speed_denominator	A 16 bit unsigned value that represents 
 *                                                      the denominator of the speed. The value 
 *                                                      0 (zero) is illegal here.
 *
 *  \return           STATUS                 OK if request posted to VOD (iEngine)
 *                                                   ERROR otherwise.
 *    
 ******************************************************************************/
extern STATUS APIVOD_StreamPlay(ULONG position_start, ULONG position_end, 
								SHORT speed_numerator, USHORT speed_denominator);

/****************************************************************************
 *
 *  Function Name : APIVOD_StreamJump
 ******************************************************************************/
/*!
 *   \brief        Called by the application to request an active stream be jumped.                
 *
 *                  The asynchronous result of this call will be one of the 
 *                  known EV_VOD_xxx events.
 *
 *  \param[in]     position_pause		A 32 bit value in milliseconds where 
 *                                                     the stream shall pause.
 *  \param[in]     position_start		A 32 bit value in millseconds from 
 *	                                                 where playback will start.
 *  \param[in]     speed_numerator	A 16 bit signed value that represents 
 *                                                     the direction of playback (+ve), and 
 *                                                      the speed numerator.
 * \param[in]     speed_denominator	A 16 bit unsigned value that represents 
 *                                                      the	denominator of the speed. The value 
 *                                                     0 (zero) is illegal here.
 *
 *  \return          STATUS                   OK if request posted to VOD (iEngine)
 *                                                    ERROR otherwise.
 *    
 ******************************************************************************/
extern STATUS APIVOD_StreamJump(ULONG position_pause, ULONG position_start, 
								SHORT speed_numerator, USHORT speed_denominator);
/*! @} */

#endif /* __api_vod_h__ */
