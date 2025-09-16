/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: declare all "GetFactory" functions for factories, in order to avoid
  having a 1-line header for each factory.

\*****************************************************************************/
#ifndef _PLUGIN_FACTORIES_H_
#define _PLUGIN_FACTORIES_H_


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS REC_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **p_rec_factory);
/*!<
  \Description: Create a recording job factory.
  \Parameters: 
	  \- p_rec_factory : Factory to create
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **p_live_factory);
/*!<
  \Description: Create a live job factory.
  \Parameters: 
	  \- p_live_factory : Factory to create
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RB_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **p_rb_actory);
/*!<
  \Description: Create a RB job factory.
  \Parameters: 
	  \- p_rb_actory : Factory to create
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CDL_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **p_factory);
/*!<
  \Description: Create a CDL job factory.
  \Parameters: 
	  \- p_rb_actory : Factory to create
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DA_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **p_factory);
/*!<
  \Description: Create a DA job factory.
  \Parameters: 
	  \- p_rb_actory : Factory to create
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void TUNER_IMM_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory_addr);
/*!<
  \Description: Returns a pointer to the tuner immediate factory.
				The returned conflict factory's virtual functions may be used after this call
  \Parameters: 
      \- p_factory_Addr : Address of a pointer to the returned factory.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TUNER_BOOK_FACTORY_GetFactory(
	_in_	int					max_num_conflicts,
	_out_	CONFLICT_FACTORY	**p_factory_addr);
/*!<
  \Description: Returns a pointer to the tuner booking factory.
				The returned conflict factory's virtual functions may be used after this call
  \Parameters:
		\- max_num_conflicts : Run-time limitation on the number of opened 
			conflicts, can be smaller or equal to MAX_TUNER_BOOK_CONFLICTS
		\- p_factory_addr : Address of a pointer to the returned factory.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void REMINDER_BOOK_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory_addr);
/*!<
  \Description: Returns a pointer to the Reminder Booking Conflict factory.
				The returned conflict factory's virtual functions may be used after this call
  \Parameters: 
      \- p_factory_addr : Address of a pointer to the returned factory.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void DISK_SAVE_FACTORY_GetFactory(
                _out_           CONFLICT_FACTORY          **p_factory_addr);
/*!<
  \Description: Returns a pointer to the disk save factory.
				The returned conflict factory's virtual functions may be used after this call
  \Parameters:
      \- p_factory_addr : Address of a pointer to the returned factory.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void DISK_IMM_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory_addr);
/*!<
  \Description: Returns a pointer to the disk immediate factory.
				The returned conflict factory's virtual functions may be used after this call
  \Parameters: 
      \- p_factory_addr : Address of a pointer to the returned factory.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void DISK_BOOK_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory_addr);
/*!<
  \Description: Returns a pointer to the disk immediate factory.
				The returned conflict factory's virtual functions may be used after this call
  \Parameters: 
      \- p_factory_addr : Address of a pointer to the returned factory.
  \Returns: void
\*===========================================================================*/
#if defined (XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined (XTVSER_FEATURE_STREAMING_SUPPORT)	
PUBFUNC void DECODER_IMM_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory);
/*!<
  \Description: Returns a pointer to the decoder immediate factory.
				The returned conflict factory's virtual functions may be used after this call
  \Parameters: 
      \- p_factory_addr : Address of a pointer to the returned factory.
  \Returns: void
\*===========================================================================*/
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PUBFUNC XSTATUS TRANSCODE_JOB_FACTORY_Create(_out_ RCM_JOB_FACTORY **    p_transcode_job_factory);
/*!<
  \Description: Create a transcode job factory.
  \Parameters: 
	  \- p_transcode_job_factory : Factory to create
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
#endif/*XTVSER_FEATURE_SIDELOADING_SUPPORT*/

#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
PUBFUNC XSTATUS CONTENT_STREAM_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **p_cont_str_factory);
/*!<
  \Description: Create a content stream job factory.
  \Parameters: 
	  \- p_cont_str_factory : Factory to create
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

/*===========================================================================*/
#endif/*XTVSER_FEATURE_STREAMING_SUPPORT*/

PUBFUNC XSTATUS STREAMING_JOB_FACTORY_CreateFactory(_out_ RCM_JOB_FACTORY **     p_streaming_job_factory);
#endif /* _PLUGIN_FACTORIES_H_ */

