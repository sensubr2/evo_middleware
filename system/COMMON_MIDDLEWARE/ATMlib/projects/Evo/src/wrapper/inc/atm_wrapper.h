/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef ATM_WRAPPER_H
#define ATM_WRAPPER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief Config file name */
#define ATM_CONFIG_FILE_NAME ("atm.cfg")

/** @brief ATM's sub-components handle*/
#define E_ATM_COMP_HANDLE_ATMLIB  0U
#define E_ATM_COMP_HANDLE_LAST    1U
#if defined(__LP64__)
/** @brief Message info */
typedef union ATM_MSG_INFO_ {
	char		c[16];
	uint16_t	s[8];
	uintptr_t	l[2];
	void*		vfp[2];
} ATM_MSG_INFO ;
#else
/** @brief Message info */
typedef union ATM_MSG_INFO_ {
	char		c[8];
	uint16_t	s[4];
	uint32_t	l[2];
	void*		vfp[2];
} ATM_MSG_INFO ;
#endif
/** @brief Message structure */
typedef struct ATM_MSG_
{
	uint16_t		msg_class;
	uint16_t		type;
	ATM_MSG_INFO	info;
} ATM_MSG;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif  /* ATM_WRAPPER_H */
