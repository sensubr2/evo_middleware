/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Implementation of the RCM descriptor

  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
//#include "rcm_common.h"
#include "rcm_descriptor.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("rcm_descriptor.c", RCM)

#define INNER_MASK		(0x7)
#define EXTERNAL_SHIFT	(3)
#define CHAR_SIZE		(8)
#define MIN(a,b)		(((a)<(b))?(a):(b))

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void read_char(_in_ char source, 
					   _in_ int offset,
					   _in_ int num,
					   _out_ char *p_result);

PRVFUNC void write_char(_in_ char *p_dest, 
						_in_ char source, 
						_in_ int offset, 
						_in_ int num);

PRVFUNC void prepare_char_mask(_in_ int offset, 
							   _in_ int num, 
							   _out_ char *p_result);

PRVFUNC void read_field(_in_ char *p_dst, 
						_in_ char *p_src, 
						_in_ int field_offset, 
						_in_ int field_size);

PRVFUNC void write_field(_in_ char *p_dst, 
						 _in_ char *p_src, 
						 _in_ int field_offset, 
						 _in_ int field_size);

PRVFUNC void bit_memcpy(_in_ char *p_dst, 
						_in_ int dst_inner_offset, 
						_in_ char *p_src, 
						_in_ int src_inner_offset, 
						_in_ int num_to_copy);

PRVFUNC void validate_descriptor(_in_ RCM_DESCRIPTOR *p_descriptor, 
								 _in_ int word_size, 
								 _out_ XBOOL *p_is_valid);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS RCM_DESCRIPTOR_CreateWord(
	_in_			XULONG				word_buffer_size,
	_in_			RCM_DESCRIPTOR		*p_descriptor,
	_in_			void				*fields_buffer[],
	_out_			char				word_buffer[])
{
	XDEBUG_DEFINE_FUNC(RCM_DESCRIPTOR_CreateWord)

	XSTATUS stat = X_OK;
	int i = 0;
	int offset = 0;
	XBOOL is_valid = XFALSE;

	validate_descriptor(p_descriptor, word_buffer_size, &is_valid);
	
	if (is_valid == XFALSE)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	for(i = 0 ; i < p_descriptor->list_size ; i++)
	{
		write_field(word_buffer, (char *)fields_buffer[i], offset, 
			p_descriptor->fields_list[i]);
		offset += p_descriptor->fields_list[i];
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS RCM_DESCRIPTOR_ParseWord(
	_in_			char				word_buffer[],
	_in_			XULONG				word_buffer_size,
	_in_			RCM_DESCRIPTOR		*p_descriptor,
	_out_			void				*fields_buffer[])
{
	XDEBUG_DEFINE_FUNC(RCM_DESCRIPTOR_ParseWord)

	XSTATUS stat = X_OK;
	int i = 0;
	int offset = 0;
	XBOOL is_valid = XFALSE;

	validate_descriptor (p_descriptor, word_buffer_size, &is_valid);
	if (is_valid == XFALSE)
	{
		XERR_RAISE(stat, X_ERROR);
	}

	for(i = 0 ; i < p_descriptor->list_size ; i++)
	{
		read_field((char *)fields_buffer[i], word_buffer, offset, 
			p_descriptor->fields_list[i]);
		offset += p_descriptor->fields_list[i];
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void bit_memcpy(_in_ char *p_dst, 
						_in_ int dst_inner_offset, 
						_in_ char *p_src, 
						_in_ int src_inner_offset, 
						_in_ int num_to_copy)
/*!<
  \Description: Copies num_to_copy bits from p_src with offset src_inner_offset
				into p_dst with dst_inner_offset.
  \Parameters: 
      \- p_dst : Destination address
      \- dst_inner_offset : Destination inner offset
      \- p_src : Source address
      \- src_inner_offset : Source inner offset
      \- num_to_copy : Number of bits to copy
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	int num_next = 0;
	int src_char_index = 0;
	int dst_char_index = 0;
	char current;
	int left_for_copying = num_to_copy;

	while(left_for_copying > 0)
	{
		num_next = MIN(CHAR_SIZE-src_inner_offset, num_to_copy);
		num_next = MIN(CHAR_SIZE-dst_inner_offset, num_next);
		
		read_char(p_src[src_char_index], 
			src_inner_offset, 
			num_next, 
			&current);

		write_char(
			&p_dst[dst_char_index], 
			current, 
			dst_inner_offset, 
			num_next);

		left_for_copying -= num_next;

		dst_inner_offset += num_next;
		if(dst_inner_offset == CHAR_SIZE)
		{
			++dst_char_index;
			dst_inner_offset = 0;
		}

		src_inner_offset += num_next;
		if(src_inner_offset == CHAR_SIZE)
		{
			++src_char_index;
			src_inner_offset = 0;
		}
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void write_field(_in_ char *p_dst, 
						 _in_ char *p_src, 
						 _in_ int field_offset, 
						 _in_ int field_size)
/*!<
  \Description: Writes a field from p_src with offset field_offest and size
				field_size into p_dst
  \Parameters: 
      \- p_dst : Destination buffer
      \- p_src : Source buffer
      \- field_offset : Offest withing source buffer 
      \- field_size : Size of field to read.
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	bit_memcpy(
		&p_dst[field_offset >> EXTERNAL_SHIFT]	/* destination address */,
		field_offset & INNER_MASK				/* destination inner offset */,
		p_src									/* source address */, 
		0										/* source inner offset */,
		field_size								/* num to copy */);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void read_field(_in_ char *p_dst, 
						_in_ char *p_src, 
						_in_ int field_offset, 
						_in_ int field_size)
/*!<
  \Description: Reads field from p_src with offest field_offset and
				field size field_size into p_dst.
  \Parameters: 
      \- p_dst : Destination buffer
      \- p_src : Source buffer
      \- field_offset : Offest withing source buffer 
      \- field_size : Size of field to read.
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	bit_memcpy(
		p_dst									/* destination address */,
		0										/* destination inner offset */,
		&p_src[field_offset >> EXTERNAL_SHIFT]	/* source address */, 
		field_offset & INNER_MASK				/* source inner offset */,
		field_size								/* num to copy */);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void read_char(_in_ char source,
					   _in_ int offset,
					   _in_ int num,
					   _out_ char *p_result)
/*!<
  \Description: Read a char 'num' bits from 'source' with offset 'offset'
				into p_result.
  \Parameters: 
      \- source : Source char
      \- offset : Offset within source char
      \- num : Num of bits to read.
      \- p_result : Result buffer
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	char mask;
	char masked_result = 0;

	prepare_char_mask(offset, num, &mask);

	masked_result = source & mask;

	*p_result = (masked_result >> offset);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void write_char(_in_ char *p_dest, 
						_in_ char source, 
						_in_ int offset, 
						_in_ int num)
/*!<
  \Description: Write 'num' bits from 'source' with offset 'offset'
				into p_dest.
  \Parameters: 
	  \- p_dest : Destination buffer
      \- source : Source char
      \- offset : Offset within source char
      \- num : Num of bits to read.
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	char mask;

	prepare_char_mask(offset, num, &mask);
	(*p_dest) &= ~mask;

	source <<= offset;
	source &= mask;

	(*p_dest) |= source;
}


/*---------------------------------------------------------------------------*/
PRVFUNC void prepare_char_mask(_in_ int offset, 
							   _in_ int num, 
							   _out_ char *p_result)
/*!<
  \Description: Generates a mask for reading 'num' bits with offset 'offset'
  \Parameters: 
      \- offset : Offset of bits to read
      \- num : Number of bits to read
      \- p_result : MAsk generated.
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	unsigned char bits_to_read = 1 << (offset);
	unsigned int mask = 1 << (offset + num);

	--bits_to_read;
	--mask;

	*p_result = mask & (~bits_to_read); /* complement bits_to_read */
}

/*---------------------------------------------------------------------------*/
PRVFUNC void validate_descriptor(_in_ RCM_DESCRIPTOR *p_descriptor, 
								 _in_ int word_size, 
								 _out_ XBOOL *p_is_valid)
/*!<
  \Description: Verify descriptor correctness.
  \Parameters: 
      \- p_descriptor : Descriptor to check
      \- word_size : Size of word represented by descriptor
      \- p_is_valid : XTRUE if valid descriptor, XFALSE otherwise
  \Returns: void
\*---------------------------------------------------------------------------*/
{
	int i = 0; /* Loop variable */
	int descriptor_word_size = 0;

	for (i = 0; i < p_descriptor->list_size; ++i)
	{
		descriptor_word_size += p_descriptor->fields_list[i];
	}

	*p_is_valid = ( (0 <= word_size) && (descriptor_word_size <= word_size) );
}
