/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: API for creating and parsing words according to predefined field
			sizes.

  
\*****************************************************************************/


#ifndef _RCM_DESCRIPTOR_H_
#define _RCM_DESCRIPTOR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Descriptor - 
	fields_list - describes fields sizes
	list_size - Size of fields_list */
typedef struct _RCM_DESCRIPTOR{
	int	*fields_list;
	int	list_size;
}RCM_DESCRIPTOR;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_DESCRIPTOR_CreateWord(
	_in_			XULONG				word_buffer_size,
	_in_			RCM_DESCRIPTOR		*p_descriptor,
	_in_			void				*fields_buffer[],
	_out_			char				word_buffer[]);
/*!<
  \Description: Creates a word out of given fields, according to descriptor.
				The descriptor holds the fields sizes.
  \Parameters: 
      \- word_buffer_size : Size of buffer allocated for created word.
      \- p_descriptor : Fields descriptor
      \- fields_buffer[] : Fields from which word is created
      \- word_buffer[] : Created word
  \Returns: X_OK or X_ERROR
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS RCM_DESCRIPTOR_ParseWord(
	_in_			char				word_buffer[],
	_in_			XULONG				word_buffer_size,
	_in_			RCM_DESCRIPTOR		*p_descriptor,
	_out_			void				*fields_buffer[]);
/*!<
  \Description: Parses a word into fields
  \Parameters: 
      \- word_buffer[] : Word to parse
      \- word_buffer_size : Size of word to parse
      \- p_descriptor : Fields descriptor
      \- fields_buffer[] : Parsed fields
  \Returns: X_OK or X_ERROR
\*===========================================================================*/

#endif /* _RCM_DESCRIPTOR_H_ */

