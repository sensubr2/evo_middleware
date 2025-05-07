/*****************************************************************************
*  Copyright (c) 2002  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    
*  Task/Module Name    :    
*  File Name           :
*  Author              :    Dave Willetts
*  Originated          :
*
*  Description         : We build a huffman tree to encode/decode and hopefully
*                      : compress eit name and synopsis information.  The tree
* : is stored in the global variable "ULONG node[512]".  As there are only
* : 256 leaves to the tree it only needs a total of 511 nodes, so the 512th
* : node is used to store an often looked at value - the depth of the leaf
* : that represents zero.  Each node has 32 bits of information available.  The
* : bottom 9 bits give the offset into the array of the right child, the next 9
* : bits give the offset into the array of the left child, and the next 9 bits
* : the offset into the array of the parent.  Where a node does not have a
* : parent or child, the relavant offset is set to 0x1ff - an invalid value - by
* : the macro INIT_NODE.
* :
* : The tree is built in the standard huffman way - linking the two nodes with
* : the lowest weight via a parent which is given the combined weight of the
* : children.
* :
* : This is a simplified description.  Actually we use two huffman trees.  One
* : for the 0th, 2nd, 4th, ... characters in the name/synopsis string, and one
* : for the 1st, 3rd, ... characters.  It turns out that with UNICODE double
* : characters this gives significantly better compression, and slightly better
* : compression even for ANSI strings at no extra processor cost and at a 3k
* : memory cost that is more than recouped by the better compression achieved.
* :
* : The strings we are given to encode are either terminated with a nul
* : character, or in the case of UNICODE strings, with a (nul,nul) character.
* : A (nul,notnul) or a (notnul,nul) character DOES NOT terminate a UNICODE
* : string.  Compression is done by keeping a running total of the number of
* : bits written to the output string.  For each character to compress we start
* : at the character's leafnode and walk back up the tree counting the number of
* : steps as we go.  This unfortunately encodes the character backwards, so we
* : then swap the bits we have just encoded.  We halt encoding if we start to
* : run out of space in the output buffer, backing up if necessary to ensure the
* : huffman encoding is terminated with the correct encoding of a string
* : terminator appropriate to whether the string is UNICODE or ANSI.
* :
* : Decoding is done by following the huffman tree down, reading one bit at a
* : time from the encoded string.  Once again care has to be taken if the
* : output string has to be truncated that UNICODE strings are properly
* : terminated.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   blands  $$Date:   Sep 08 2004 13:51:26  $
*
******************************************************************************/

#undef TESTFRAME_DEBUG

/* ANSI includes */
#ifdef TESTFRAME_DEBUG
#include <stdio.h>
#endif
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

#include "apiinit.h"
#include "core_cfg.h"

/* Intermodule includes */
#include "huffman.h"
#include "coredbg.h"
#include "dvb.h"
#include "cmi_cmm.h"


#define STATS_NEEDED (60000) /* Must be less than 2 * 65535 to avoid ending up with
the final node overflowing its weight member. */

/* We encode for 256 values */
#define ALPHABET     (256)
/* The 512th node in the tree doesn't exist */
#define NO_NODE      (511)
#define ROOT_NODE  (510)

/* The top node instead carries the number of bits used to encode zero
   (for quick lookup later) */
#define ZERO_CODE_NODE (511)

typedef ULONG NODE;

static UBYTE f_huff_state = HUFF_NOT_INITIALISED;
static ULONG f_huff_seen = 0;

/* This array will hold the Huffman decoding/encoding tree with 2n-1 nodes.  An
   extra node is kept in which to store the length of the encoding of zero. */
static NODE node[(2*ALPHABET-1)+1][2];/* 4kb */
static USHORT weight[2*ALPHABET-1][2];/* 2kb */

#define ODD(x) ((x) & 1)

/* Nodes store 9 bits for each of left/right/parent pointers (there being 511 *
 * active nodes).  Thus we need the following macros to extract the pointers. *
 * The top 5 bits are unused.                                                 */
#define GETRIGHT(i,j)         ((USHORT)(node[i][j] & 0x000001ff))
#define SETRIGHT(i,j,r)  (node[i][j] = (node[i][j] & 0xfffffe00) | ((ULONG)r & 0x000001ff))

#define GETLEFT(i,j)         ((USHORT)((node[i][j] & 0x0003fe00) >> 9))
#define SETLEFT(i,j,l)   (node[i][j] = (node[i][j] & 0xfffc01ff) | (((ULONG)l<<9) & 0x0003fe00))

#define GETPARENT(i,j)       ((USHORT)((node[i][j] & 0x07fc0000) >> 18))
#define SETPARENT(i,j,p) (node[i][j] = (node[i][j] & 0xf803ffff) | (((ULONG)p<<18) & 0x07fc0000))

#define INIT_NODE(i,j)  SETRIGHT(i,j,NO_NODE);SETLEFT(i,j,NO_NODE);SETPARENT(i, j, NO_NODE)

/*******************************************************************************
*
* Function Name : BuildTreeMain
* Description   : This function uses the collected statistics to build a Huffman tree
*
* Parameters    :
*      j        : Which tree to build (0 for even, 1 for odd)
* Changes       : Global array "node"
* Returns       :
*
******************************************************************************/
static void BuildTreeMain(USHORT j)
{
    USHORT i;
    USHORT nextfree;
    USHORT lowest = 0, nextlowest = 0;
    USHORT lowestweight, nextlowestweight, thisweight;

    /* Initialise data structures */
    for(i = 0; i < (2*ALPHABET-1); i++)
    {
        INIT_NODE(i, j);
    }

    /* Start with the first parent node and assign children to it.  Keep going
    until we have assigned children to the root node.  Tree built. */
    for(nextfree = ALPHABET; nextfree < (2*ALPHABET-1); nextfree++)
    {
        lowestweight = 0xFFFF;
        nextlowestweight = 0xFFFF;
    /* Choose the two lowest weight nodes to
       be children of the nextfree node */
        for(i = 0; i < nextfree; i++)
        {
            if(GETPARENT(i,j) != NO_NODE)
    /* We have already given this node a parent */
            {
                continue;
            }
            thisweight = weight[i][j];
            if(thisweight < lowestweight)
            {
            /* Found the lowest so far, shuffle best to nextbest and store */
            /* We know that we will find 2 nodes with weights less
               than 0xffff.  This is why we limit the total statistics
               gathered to STATS_NEEDED. */
                nextlowest = lowest;/*lint !e530 */
                nextlowestweight = lowestweight;
                lowest = i;
                lowestweight = thisweight;
            }
            else if(thisweight < nextlowestweight)
            {
    /* Found the next lowest so far */
                nextlowest = i;
                nextlowestweight = thisweight;
            }
        }
    /* Set up the parent node.  If we get too deep then fake the depth to avoid an overflow;
       we know we will be coming back here later to do it properly with a shallower tree. */
        SETLEFT(nextfree, j, lowest);
    /* We know that there will be two nodes found, nextlowest WILL be
       initialised. */
        /*lint -save -e644 */
        SETRIGHT(nextfree, j, nextlowest);
        /*lint -restore */
        SETPARENT(lowest, j, nextfree);
        SETPARENT(nextlowest, j, nextfree);
        weight[nextfree][j] = weight[lowest][j] + weight[nextlowest][j];
    }

    /* Finally put the number of bits in the encoding of the nul character in the ZERO_CODE_NODE */
    i = 0;
    nextfree = 0;
    while(nextfree != ROOT_NODE)
    {
        i++;
        nextfree = GETPARENT(nextfree, j);
    }
    node[ZERO_CODE_NODE][j] = i;
}

/*******************************************************************************
*
* Function Name : BuildHuffman
* Description   : Driver engine for BuildTreeMain().
*
* Parameters    : None
* Changes       :
* Returns       :
*
******************************************************************************/
#ifdef TESTFRAME_DEBUG
static void print_code(USHORT node_ptr, USHORT j)
{
    USHORT next_node;
    if(node_ptr == ROOT_NODE)
    {
        return;
    }
    next_node = GETPARENT(node_ptr, j);
    print_code(next_node, j);
    if(GETRIGHT(next_node, j) == node_ptr)
    {
        printf("1");
    }
    else
    {
        printf("0");
    }
    return;
}
#endif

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
void BuildHuffman(void)
{
    USHORT j;
#ifdef TESTFRAME_DEBUG
    USHORT i;
#endif
    for(j = 0; j < 2; j++)/* Do both trees */
    {
        BuildTreeMain(j);
#ifdef TESTFRAME_DEBUG
        for(i = 0; i < ALPHABET; i++)
        {
--            printf("Character %02X, code ", i);
            print_code(i, j);
            printf("\n");
        }
#endif
    }
    f_huff_state = HUFF_READY;
}

/*******************************************************************************
*
* Function Name : AddStats
* Description   : Given a string this function adds the contents of the string
*      into the global table of letter frequencies.
* Parameters : inbuf     : The string to scan
*            : input_len : length of input string
* Changes :
* Returns :
*
******************************************************************************/
static void AddStats(UBYTE *inbuf, USHORT input_len)
{
    USHORT count = 0;

    while(count < input_len)
    {
        weight[(int)inbuf[count]][ODD(count)]++;
        f_huff_seen++;
        if(f_huff_seen >= STATS_NEEDED)
        {
            f_huff_state = HUFF_BUILD_TREE;
            return;
        }
        count++;
    }
}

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
USHORT WhatLengthCompressed(UBYTE *inbuf, USHORT input_len)
{
    USHORT count = 0;/* Number of bits used */
    USHORT bytes = 0;/* Number of bytes read */
    USHORT byte_to_encode = 0;
    USHORT last_encoded;
    USHORT node_ptr;
    BOOLEAN more_string = TRUE, more_code = TRUE;
    BOOLEAN unicode = (inbuf[0] == (UBYTE)DVB_UNICODE_PRE || inbuf[0] == (UBYTE)DVB_GB2312_PRE);

    /* CQ258458: The synopsis information displayed is not completely in Russian.
    This fix is added for Viasat, for Baltic languages Huffman Compression is failing,
    for DVB_8859_EXT_PRE next two bytes contains the information about the character set,
    as the first byte after the prefix DVB_8859_EXT_PRE is zero, and during Huffman compression
    this byte is considered as the end of the string, hence only first byte of the string is compressed. */
    if(inbuf[0] == DVB_8859_EXT_PRE)
    {
        if( (inbuf[1] != 0x00) || (inbuf[2] == 0x00) )
        {
            EIT_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "WhatLengthCompressed", "Unexpected extended byte values DVB_8859_EXT_PRE: inbuf[1] 0x%x  inbuf[2] 0x%x", inbuf[1], inbuf[2]));
        }
        
        if(inbuf[1] == 0x00)
        {    
            inbuf[1] = 0xff;
        }
    }

    if(unicode)
    {
        input_len = ((input_len + 1) & ~1) - 1;
        /* Force odd length by shortening even strings by one */
    }

    switch(f_huff_state)
    {
        case HUFF_READY:
        more_string = TRUE;
        while(more_string)
        {
            more_code = TRUE;
            last_encoded = byte_to_encode;/*lint !e530 */
            /* byte_to_encode is not initialised for the line above the first
               time round the loop.  However last_encoded will never be read
               until the loop has been traversed at least twice, by which time
               byte_to_encode WILL have been initialised long enough for
               last_encoded to be initialised too.  See later comment. */

            byte_to_encode = ((bytes >= input_len) ? 0 : inbuf[bytes]);
            node_ptr = byte_to_encode;
            while(more_code)
            {
                if(node_ptr == ROOT_NODE)
                {
                    more_code = FALSE;
                }
                else
                {
                    count++;
                    node_ptr = GETPARENT(node_ptr, ODD(bytes));
                }
            }
            if((byte_to_encode == 0) &&
               ((!unicode) ||
                ((last_encoded == 0) && ((bytes & 1) != 1))))
            {
                /* If this is the first time round the loop and byte_to_encode
                   is zero, then unicode is zero and last_encoded will not be
                   referenced.  If this is the first time round the loop and
                   byte_to_encode is nonzero, last_encoded will not be
                   referenced.  If this is not the first time round the loop
                   last_encoded will now be properly initialised. */
                more_string = FALSE;
            }
            if(bytes == input_len + (unicode?2:1))
            {
                more_string = FALSE;
            }
            bytes++;
        }
        return count;

        case HUFF_NOT_INITIALISED:
        InvalidateHuffman();
        /* Fall through */

        case HUFF_COLLECTING_STATS:
        AddStats(inbuf, input_len);
        /* Fall through */
        
        case HUFF_BUILD_TREE: /* nothing to do waitng for tree to be built */
        return HUFF_ERROR;/* Invalid result, must be picked up by caller */

        default:
        return HUFF_ERROR;/* Invalid state, try to survive gracefully */
    }
}

static const UBYTE bit_lookup[8] = {0x80,0x40,0x20,0x10,0x08,0x04,0x02,0x01};
static void SetBit(UBYTE *buf, ULONG num, BOOLEAN val)
{
    ULONG byte = num / 8;
    USHORT bit = (USHORT)num & 7;

    if(val)
    {
        buf[byte] |= bit_lookup[bit];
    }
    else
    {
        buf[byte] &= ~bit_lookup[bit];
    }
}

static BOOLEAN GetBit(UBYTE *buf, ULONG num)
{
    ULONG byte = num >> 3;
    USHORT bit = (USHORT)num & 7;
    return ((buf[byte] & bit_lookup[bit]) != 0);
}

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

STATUS CopyAndCompress(UBYTE *inbuf, UBYTE *comp_outbuf, USHORT input_len, USHORT output_len, ULONG *used)
{
    USHORT count, node_ptr, j;
    ULONG towrite, back_written, reverse_from, i;
    BOOLEAN more_string, terminating;
    BOOLEAN unicode = (inbuf[0] == (UBYTE)DVB_UNICODE_PRE || inbuf[0] == (UBYTE)DVB_GB2312_PRE);

    *used= 0;

    /* CQ258458: The synopsis information displayed is not completely in Russian.
    This fix is added for Viasat, for Baltic languages Huffman Compression is failing,
    for DVB_8859_EXT_PRE next two bytes contains the information about the character set,
    as the first byte after the prefix DVB_8859_EXT_PRE is zero, and during Huffman compression
    this byte is considered as the end of the string, hence only first byte of the string is compressed. */
    if(inbuf[0] == DVB_8859_EXT_PRE)
    {
        if( (inbuf[1] != 0x00) || (inbuf[2] == 0x00) )
        {
            EIT_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CopyAndCompress", "Unexpected extended byte values DVB_8859_EXT_PRE: inbuf[1] 0x%x  inbuf[2] 0x%x", inbuf[1], inbuf[2]));
        }

        if(inbuf[1] == 0)
        {
            inbuf[1] = 0xff;
        }
    }

    if(f_huff_state != HUFF_READY)
    {
        return(NOT_OK);
    }

    if(unicode)
    {
        input_len = ((input_len + 1) & ~1) - 1;
        /* Force odd length by shortening even strings by one */
    }

    back_written = 0;
    towrite = (ULONG)output_len << 3;
    count = 0;

    more_string = TRUE;
    terminating = FALSE;
    while(more_string)
    {
        if(*used + node[ZERO_CODE_NODE][ODD(count)] + (unicode ? node[ZERO_CODE_NODE][ODD(count+1)] : 0) > towrite)
    /* Not enough room for termination.  Back up and terminate */
        {
            terminating = TRUE;
            *used = back_written;
        }
        if(terminating){
            more_string = FALSE;
        }
        back_written = *used;/* So we can back up and terminate if necessary */

        for(j = 0; j < ((unicode && (count > 1)) ? 2 : 1); j++)/* Do a complete unicode character if necessary */
        {
            reverse_from = *used;
            node_ptr = terminating ? 0 : inbuf[count];
            while(node_ptr != ROOT_NODE)
            {
                if(*used == towrite)/* Run out of room */
                {
                    break;
                }
                if(GETRIGHT(GETPARENT(node_ptr, ODD(count)), ODD(count)) == node_ptr)
                {
                    SetBit(comp_outbuf, *used, TRUE);
                }
                else
                {
                    SetBit(comp_outbuf, *used, FALSE);
                }
                node_ptr = GETPARENT(node_ptr, ODD(count));
                (*used)++;
            }
            for(i = 0; i < ((*used - reverse_from) >> 1); i++)
            {
                BOOLEAN temp_bit;
                temp_bit = GetBit(comp_outbuf, reverse_from + i);
                SetBit(comp_outbuf, reverse_from + i, GetBit(comp_outbuf, *used - i - 1));
                SetBit(comp_outbuf, *used - i - 1, temp_bit);
            }
            count++;
        }
        if((inbuf[count-1] == 0) &&
           ((!unicode) ||
            (inbuf[count-2] == 0)))
        {
    /* We just encoded a valid termination */
            more_string = FALSE;
        }
        if(count >= input_len)
        {
            terminating = (BOOLEAN)1;
        }
    }

    return(OK);
}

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
*                     used - number of bytes used in out_buf;
*
******************************************************************************/
STATUS CopyAndExpand(UBYTE *comp_inbuf, UBYTE *outbuf, USHORT maxlen, USHORT *used)
{
    UBYTE *byte = comp_inbuf, mask;
    USHORT bit = 8, nodepos, written = 0;
    BOOLEAN unicode = FALSE, expanding;
    if(f_huff_state != HUFF_READY)
    {
        return(NOT_OK);
    }
    
    *used = 0;
    mask = *byte;
    /* Keep going until we run out of input or room for output.  Even if we are
       fed a broken huffman encoding we will exit this loop when we run out of
       room in the output string. */
    nodepos = ROOT_NODE;/* Start at the root of the tree */
    expanding = TRUE;
    while(expanding)/* Keep going until we have decoded this character */
    {
        if((mask & 0x80) == 0)
        {
            nodepos = GETLEFT(nodepos, ODD(written));
        }
        else
        {
            nodepos = GETRIGHT(nodepos, ODD(written));
        }
        
        mask <<= 1;
        bit--;
        
        if(bit == 0)
        {/* Time to refill (mask) */
            bit = 8;
            byte++;
            mask = *byte;
        }
        
        if(nodepos < ALPHABET)
        {/* We've got to a leaf node */
            outbuf[written] = (UBYTE)nodepos;
            if(written == 0 && (outbuf[0] == DVB_UNICODE_PRE || outbuf[0] == DVB_GB2312_PRE))
            {/* Are we dealing with unicode? */
                unicode = (BOOLEAN)1;
            }
            if((outbuf[written] == 0) &&
               ((!unicode) ||
                (((written & 1) == 0) &&
                 (outbuf[written-1] == 0))))
            {
                expanding = FALSE;/* Just written an ANSI/Unicode terminator */
            }
            else if(unicode && ((written & 1) == 0) && (written > maxlen - 5))
            {
                expanding = FALSE;/* Only room for a unicode terminator */
            }
            else if(!unicode && (written > maxlen - 3))
            {
                expanding = FALSE;/* Only room for a terminator */
            }
            else
            {
                written++;
                nodepos = ROOT_NODE;
            }
        }
    }

    /* Pad with nuls */
    written++;
    *used = written;    
    while(written < maxlen)
    {
        outbuf[written] = 0;
        written++;
    }

    /* CQ258458: The synopsis information displayed is not completely in Russian.
    This fix is added for Viasat, for Baltic languages Huffman Compression is failing,
    for DVB_8859_EXT_PRE next two bytes contains the information about the character set,
    as the first byte after the prefix DVB_8859_EXT_PRE is zero, and during Huffman compression
    this byte is considered as the end of the string, hence only first byte of the string is compressed. */
    if(outbuf[0] == DVB_8859_EXT_PRE)
    {
        if(outbuf[1] == 0xff)
        {
            outbuf[1] = 0x00;
        }
    }
    
    /* The following check is to ensure that the prefix value is inserted once into the string and the 
       prefix is being inserted into string as OCN does not transmit the prefix */

           
    if( (core_config_params.prefix_for_dvb_text != DVB_TEXT_PREFIX_DEFAULT) && (outbuf[0] > HIGHEST_DVB_PREFIX))
    {
        if( ((*used) + 1) >= maxlen)
        {
            (*used)--;
            memmove(&outbuf[1], &outbuf[0], (*used));
            outbuf[0] = (UBYTE)core_config_params.prefix_for_dvb_text;
            outbuf[ (*used)-1] = 0x00;
        }
        else
        {
            memmove(&outbuf[1], &outbuf[0], (*used));
            outbuf[0] = (UBYTE)core_config_params.prefix_for_dvb_text;                        
            (*used)++;
         }
    }
    return(OK);
}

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
void InvalidateHuffman(void)
{
    USHORT i, j;
    f_huff_state = HUFF_COLLECTING_STATS;
    f_huff_seen = 0;
    for(j = 0; j < 2; j++)
    {
        for(i = 0; i < ALPHABET; i++)
        {
            weight[i][j] = 0;
        }
    }
}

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
USHORT GetHuffmanState(void)
{
    return (f_huff_state);
}

