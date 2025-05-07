/*****************************************************************************
*  Copyright (c) 2002  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.5
*  Task/Module Name    : 
*  File Name           : huffman.h
*  Author              : Dave Willetts
*  Originated          : 
*
*  Description         : Huffman encoder for EIT synopsis
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   blands  $$Date:   Sep 08 2004 13:52:28  $
*
******************************************************************************/
#ifndef __HUFFMAN_H__
#define __HUFFMAN_H__
 

/* Huffman states */
#define HUFF_READY             (0)
#define HUFF_BUILD_TREE        (1)
#define HUFF_COLLECTING_STATS  (2)
#define HUFF_NOT_INITIALISED   (3)

#define HUFF_ERROR (0xffff)

/*******************************************************************************
*
* Function Name  : WhatLengthCompressed
* Description    : Calculates the number of bits required to store the given
*                : string after compression.
*
* Parameters     :
*      inbuf     : The string to scan
*      input_len : The length of the input string
* Changes        :
* Returns        : The length of the string in bits when compressed, or 0xffff
*                : if we do not have enough statistics yet.
*
******************************************************************************/
USHORT WhatLengthCompressed(UBYTE *inbuf, USHORT input_len);

/*******************************************************************************
*
* Function Name : CopyAndCompress
* Description   : Huffman encodes the string in inbuf into the output buffer
*      comp_outbuf.  Returns NOT_OK if we do not yet have a Huffman tree built.
*
* Parameters :
*      inbuf       : the string to be compressed
*      comp_outbuf : the buffer into which the compressed output will be placed
*      input_len   : the length of the string to be compressed in bytes
*      output_len  : the length of the output buffer in bytes
*      used        : the number of bits of the output buffer that are already used
*
* Changes :
*      comp_outbuf : the compressed result
*      used        : the number of bits used in the output buffer
*
* Returns :
*      status      : OK, unless we have not yet constructed the Huffman table when NOT_OK
*
******************************************************************************/
STATUS CopyAndCompress(UBYTE *inbuf, UBYTE *compoutbuf, USHORT input_len, USHORT output_len, ULONG *used);

/*******************************************************************************
*
* Function Name : CopyAndExpand
* Description   : Decodes a Huffman encoded string into a buffer, making sure
*      the output string is correctly terminated (nul unless Unicode when two
*      nuls on an odd boundary)
*
* Parameters :
*      comp_inbuf : A buffer containing a Huffman encoding of a string
*      outbuf     : The buffer into which the decoded string is written
*      maxlen     : The maximum number of bytes to write into the output buffer
* Changes :
*      outbuf
* Returns       : OK unless the Huffman table has not yet been built when NOT_OK
*
******************************************************************************/
STATUS CopyAndExpand(UBYTE *compinbuf, UBYTE *outbuf, USHORT maxlen, USHORT *used);

/*******************************************************************************
*
* Function Name : InvalidateHuffman
* Description   : Initialisation/Reinitialisation function.  Clears the statistics
*      tables and resets the state of the system.
*
* Parameters :
* Changes :
* Returns :
*
******************************************************************************/
void InvalidateHuffman(void);

/*******************************************************************************
*
* Function Name : BuildHuffman
* Description   : Uses collected statistics to build the Huffman tree 
*                 that is used for compression / decompression
* Parameters :
* Changes :
* Returns :
*
******************************************************************************/
void BuildHuffman(void);

/*******************************************************************************
*
* Function Name : GetHuffmanState
* Description   : Returns current huffman state
*
* Parameters :
* Changes :
* Returns : 
*           HUFF_READY
*           HUFF_BUILD_TREE
*           HUFF_COLLECTING_STATS
*           HUFF_NOT_INITIALISED
*
******************************************************************************/
USHORT GetHuffmanState(void);
 
#endif /* __HUFFEVENT_H__ */

