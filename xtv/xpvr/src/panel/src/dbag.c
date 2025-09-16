/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: data bag is as a format for for transfering parameters between modules

  ===========================================================================
  VSS file:    $Workfile: dbag.c $    $Revision:  $
  VSS last change:    $Author: dlebel $    $Date:  $    $Modtime:  $

\*****************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "dbag.h"

/*-------------------------------------------------------------------------------
 data bag structure
-------------------------------------------------------------------------------
[c0]		c[1]		 c[2]		  c[3]		  c[4]		  c[5]	.....		c[n]	
[=version=] [=actual payload length=] [==max payload length==][=====payload====...	]

payload structure
------------------
[c0]	c[1]	c[2]	c[3]		c[n]	c[n+1]	c[n+2]	c[n+3]	c[n+4]...
[tag1]	[=tag1 length=] [===tag1 data=====] [tag2]	[=tag2 length=] [==tag2 data
*/

/******************************************************************************\
  \Definitions
\******************************************************************************/
XDEBUG_DEFINE_FILE("DBAG", PVR)


#define DBAG_VERSION_LENGTH				1		/* length of field describing version */
#define DBAG_PAYLOAD_SIZE_LENGTH		2		/* length of field describing actual payload size */
#define DBAG_MAX_PAYLOAD_SIZE_LENGTH	2		/* length of field describing maximum payload size */

/* length of dbag header */
#define DBAG_HEADER_LENGTH	DBAG_VERSION_LENGTH + DBAG_PAYLOAD_SIZE_LENGTH + DBAG_MAX_PAYLOAD_SIZE_LENGTH

/* dbag offsets definitions */
#define DBAG_VERSION_POS			0
#define DBAG_PAYLOAD_SIZE_POS		(DBAG_VERSION_POS			+ DBAG_VERSION_LENGTH)
#define DBAG_MAX_PAYLOAD_SIZE_POS   (DBAG_PAYLOAD_SIZE_POS		+ DBAG_PAYLOAD_SIZE_LENGTH)
#define DBAG_PAYLOAD_START_POS		(DBAG_MAX_PAYLOAD_SIZE_POS	+ DBAG_MAX_PAYLOAD_SIZE_LENGTH)

/* decriptors length definitions */
#define TAG_LENGTH		1		/* size of tag field	*/
#define LEN_LENGTH		2		/* size of length field */

/* length of each tag header */
#define TAG_HEADER_LENGTH		TAG_LENGTH + LEN_LENGTH	

#define UINT_LENGTH		4		/* sizeof (length) uint length, saved in PVR_DBAG_SetUintItem */

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
PRVFUNC	 XSTATUS PvrDBagGetPayloadLen	(XUCHAR * pBag, int *pPayload_len);
PRVFUNC  void	 PvrDBagPrintPbag		(XUCHAR * pBag);
PRVFUNC  int	 PvrDBagGetTagPosition	(XUCHAR *pBag, int search_tag);
PRVFUNC  int	 PvrDBagBytesToInt		(XUCHAR *arr, int length);
PRVFUNC  void	 PvrDBagIntToBytes		(int num, XUCHAR *out, int length);

/******************************************************************************\
  \Variables
\******************************************************************************/

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  dbag.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_Create(XUCHAR *pBag, XULONG max_size, XULONG version)
{
    XDEBUG_DEFINE_FUNC("PVR_DBAG_Create")
	
	XSTATUS stat = X_OK;	/*function status*/

	XDEBUG_LOW_REPORT_0(0u,"Start");

	/* check that size is bigger than header size */
	if (max_size < DBAG_HEADER_LENGTH) {
		stat = X_ERROR;
		XDEBUG_HIGH_REPORT_2(0u,"ended. dbag max size:%d is too small, 0x%x", max_size, stat);
	}
	else {
		/* set pbag to 0 */
		memset (pBag, 0, (size_t) max_size);

		/* Initialize version */
		pBag[DBAG_VERSION_POS] = (XUCHAR)version;

		/* initialize max len */
		PvrDBagIntToBytes ((int) max_size, pBag + DBAG_MAX_PAYLOAD_SIZE_POS, DBAG_MAX_PAYLOAD_SIZE_LENGTH);

		PvrDBagPrintPbag (pBag);
		XDEBUG_HIGH_REPORT_2(0u,"ended. max_size = %d, 0x%x",	max_size, stat);
	}
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_SetUintItem(XUCHAR * pBag, int tag, XULONG value)
{

	XDEBUG_DEFINE_FUNC("PVR_DBAG_SetUintItem")

	XSTATUS stat= X_OK;	/*function status*/
	int i = -1;
	int pbag_payload_len = 0;
	int pbag_max_len = 0;


	XDEBUG_LOW_REPORT_1(0u,"Start, value: %d", value);

	/* Obtain pbag actual payload length */
	if (stat == X_OK) {
		stat = PvrDBagGetPayloadLen (pBag, &pbag_payload_len);
	}
	/* Obtain pbag max payload length */
	if (stat == X_OK) {
		pbag_max_len  = PvrDBagBytesToInt (pBag + DBAG_MAX_PAYLOAD_SIZE_POS, DBAG_MAX_PAYLOAD_SIZE_LENGTH);
	}
	/* check that we are not going over maximun pbag size */
	if ((stat == X_OK) && 
		((DBAG_HEADER_LENGTH + pbag_payload_len + TAG_HEADER_LENGTH + UINT_LENGTH) > pbag_max_len)) {
		stat = X_ERROR;
	}
	/* Obtain item position */
	if (stat == X_OK) {
		i = PvrDBagGetTagPosition (pBag, tag);
		if (i != -1) {
			stat = X_ERROR;
		} else {
			i = DBAG_PAYLOAD_START_POS + pbag_payload_len;
		}
	}
	/* Store the descriptor value*/
	if (stat == X_OK) {
		pBag[i] = (XUCHAR)tag;
		PvrDBagIntToBytes((int) value, pBag + i + TAG_HEADER_LENGTH , UINT_LENGTH); 
	}

	/* Store the length of the descriptor */
	if (stat == X_OK) {
		PvrDBagIntToBytes (UINT_LENGTH, pBag + i + TAG_LENGTH, LEN_LENGTH); 
	}
	/* Update pbag payload length */
	if (stat == X_OK) {
		pbag_payload_len += TAG_LENGTH + LEN_LENGTH; /* add tag + length */
		pbag_payload_len += UINT_LENGTH; /* add descriptor item length */
		PvrDBagIntToBytes (pbag_payload_len, pBag + DBAG_PAYLOAD_SIZE_POS, DBAG_PAYLOAD_SIZE_LENGTH);
	}

	PvrDBagPrintPbag (pBag);
	XDEBUG_HIGH_REPORT_2(0u,"ended. pbag_payload_len = %d, 0x%x",	pbag_payload_len, stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_GetUintItem(_in_ XUCHAR *pBag, int tag, _out_ XULONG *pValue)
{

	XDEBUG_DEFINE_FUNC("PVR_DBAG_GetUintItem")

	XSTATUS stat = X_OK;	/*function status*/
	int i = -1;

	*pValue = 0;

	/* Search for the source locator in the pbag array. */
	if (stat == X_OK) {
		i = PvrDBagGetTagPosition (pBag, tag);
		if (i == -1) {
			stat = X_ERROR;
		}
	}

	/* get int from bytes representation. */
	if (stat == X_OK) {
		*pValue  = PvrDBagBytesToInt (pBag + i + TAG_HEADER_LENGTH, UINT_LENGTH);
	}

	XDEBUG_HIGH_REPORT_2(0u,"ended. *pValue: %d, 0x%x", *pValue, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_GetLen(XUCHAR * pBag, XULONG *pLen)
{

	XDEBUG_DEFINE_FUNC("PVR_DBAG_GetLen")

	XSTATUS stat = X_OK;	/*function status*/
	int pbag_payload_len = 0;

	/* Obtain pbag actual payload length */
	if (stat == X_OK) {
		stat = PvrDBagGetPayloadLen (pBag, &pbag_payload_len);
	}
	if (stat == X_OK) {
		*pLen = (XULONG)DBAG_HEADER_LENGTH + (XULONG)pbag_payload_len;
	}

	XDEBUG_HIGH_REPORT_2(0u,"ended. *pLen: %d, 0x%x", *pLen, stat);
	return stat;
}


/*----------------------------------------------------------------------------*\
  internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrDBagGetPayloadLen (XUCHAR * pBag, int *pPayload_len)
/*!<
  \Description: Retrieves actual payload length of a pBag.
  \Parameters:
		pBag - the pbag to get its length
		pPayload_len - actual payload length of the pBag..
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PvrDBagGetPayloadLen")

	XSTATUS stat = X_OK;	/* function status */

	*pPayload_len = PvrDBagBytesToInt (pBag + DBAG_PAYLOAD_SIZE_POS, DBAG_PAYLOAD_SIZE_LENGTH);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC  void PvrDBagPrintPbag (XUCHAR * pBag)
/*!<
  \Description: Prints pbag content.
  \Parameters:
		pBag - the pbag to print
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PvrDBagPrintPbag")

	XULONG i = 0;
	char output_buffer[200]; /* buffer for printouts */
	int buffer_count = 0; /* count on allocated buffer length */
	int pbag_length = 0; /* length of the pbag */
	XSTATUS stat = X_OK;

	stat = PvrDBagGetPayloadLen (pBag, &pbag_length);
	if (!stat == X_OK) {
		return;
	}
	pbag_length += DBAG_PAYLOAD_START_POS;

	XDEBUG_LOW_REPORT_1(0u,"pbag length=%d",pbag_length);
	memset (output_buffer, 0, sizeof (output_buffer));
    if (pbag_length>0)
	{
        XDEBUG_LOW_REPORT_0(0u,"pbag content:");
	}
	/* put payload into buffer and flush it in one piece to avoid debug library prefixes */
    for (i=0;i<(XULONG)(pbag_length);i++) {
        sprintf (output_buffer + buffer_count, "%2x", pBag[i]);
		buffer_count += 2;
		if (pBag[i] > 20) {
			sprintf (output_buffer + buffer_count, "[%1c]_", pBag[i]);
			buffer_count += 4;
		} else {
			sprintf (output_buffer + buffer_count, "_");
			buffer_count += 1;
		}
		/* if buffer overruns - flush it */
		if (buffer_count >= (int)((sizeof (output_buffer) - 7))) {
			XDEBUG_LOW_REPORT_1(0u,"%s", output_buffer);
			memset (output_buffer, 0, sizeof (output_buffer));
			buffer_count = 0;
		}
	}
	XDEBUG_LOW_REPORT_1(0u,"%s", output_buffer);

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC  int PvrDBagGetTagPosition (XUCHAR *pBag, int search_tag)
/*!<
  \Description: Search for a specific tag in a pbag.
  \Parameters:
		pBag - pbag to search for the tag .
		search_tag - Tag to search for.
  \Returns: position of the tag in the array, -1 if not found.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PvrDBagGetTagPosition")

	XSTATUS stat			 = X_OK;	/*function status*/
	int		i				 = DBAG_PAYLOAD_START_POS;
	int		pbag_payload_len = 0;
	int		position		 = -1;

	/* Obtain pbag actual payload length */
	if (stat == X_OK) {
		stat = PvrDBagGetPayloadLen (pBag, &pbag_payload_len);
	}

	if (stat == X_OK) {
		/* Search through the array for the tag. */
		while(i < DBAG_PAYLOAD_START_POS + pbag_payload_len) {
			if (pBag[i] == search_tag) {  /* Tag found... */
				position = i;
				break;
			} else {
				/* Move to the next tag. */
				i += PvrDBagBytesToInt(pBag + i + TAG_LENGTH, LEN_LENGTH); /* add descriptor length */
				i += TAG_HEADER_LENGTH;									   /* add descriptor tag + length bytes */
			}
		}
	}

	/* If tag found, return it's position. Otherwise -1. */
	return position;
}

/*----------------------------------------------------------------------------*/
PRVFUNC  int PvrDBagBytesToInt (XUCHAR *arr, int length)
/*!<
  \Description: Translates array of bytes representing a number in LSBF representation
 				to an integer.
  \Parameters:
		arr - Char array containing number.
		length - Length of the array.
  \Returns: Integer value of the array.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PvrDBagBytesToInt")

	int ret_value = 0;
    int i;

    for  ( i = 0; i < length; i++ )
         ret_value = (ret_value * 256) + (int)(arr[i]);

    return ret_value;
}

/*----------------------------------------------------------------------------*/
PRVFUNC  void PvrDBagIntToBytes (int num, XUCHAR *out, int length)
/*!<
  \Description: Translates a number to an array of bytes representing that number in LSBF representation.
  \Parameters:
		num    - the number to convert
		out    - Char array to contain number.
		length - Length of the array.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PvrDBagIntToBytes")

	int i;

    for  ( i = (length - 1); i >= 0; i-- ) {
        out[i] = (XUCHAR) (num % 256);
        num = num / 256;
    }
    return;
}


