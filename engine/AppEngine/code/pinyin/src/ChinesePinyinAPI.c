/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Pinyin IME                                          *
*  File Name           :  ChinesePinyinAPI.c                                  *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  API definitions of Pinyin IME module for NF plugin  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#include <string.h>
#ifndef WIN32_VC
#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "applog.h"
#endif
#include "ChinesePinyinCfg.h"
#include "ChinesePinyinOSSupport.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinTrieNodeOps.h"
#include "ChinesePinyinAPI.h"

typedef struct
{
    PINYIN_IME_SIZE_TYPE number_string_len;
    UBYTE **possible_pinyin_strings;
    PINYIN_IME_SIZE_TYPE *possible_pinyin_string_count;
} PINYIN_IME_TRAVERSE_TRIE_TREE_NODE_ARGS;

/* Converts pinyin string into number string char by char according to T9 keyboard
	mappings */
static PINYIN_IME_STATUS PinyinAPI_ConvertPinyin2NumberStr(
    UBYTE *pinyin_str,
    PINYIN_IME_SIZE_TYPE pinyin_str_len,
    UBYTE *key_stroke_str );

/* Handler for each candidate node under given trie tree node: For a given trie node,
    extract each candidate node's pinyin strings and get the prefix with given string
    length of this pinyin string then copy it into buffer if it's not inside the buffer */
static PINYIN_IME_STATUS PinyinAPI_OutputAllCandidates(
    PINYIN_IME_TRIE_TREE_NODE *trie_node,
    void *args );

/* This function will output all prefix strings of pinyin strings with given string
    length for each candidate node which belongs to given trie node or child trie nodes
    of given trie node*/
static PINYIN_IME_STATUS PinyinAPI_GetPossiblePinyinStrings(
    PINYIN_IME_SIZE_TYPE number_string_len,
    PINYIN_IME_TRIE_TREE_NODE *trie_node_current,
    UBYTE **possible_pinyin_strings,
    PINYIN_IME_SIZE_TYPE *possible_pinyin_string_count );

#ifdef FEATURE_CHINESE_INPUT_METHOD
#ifdef EPG_PINYIN_IME_DBG
#define EPGE_DBG(param)	EPGE_PINYIN_DBG(param)
#else
#define EPGE_DBG(param)
#endif

static PINYIN_IME_STATUS PinyinAPI_ConvertPinyin2NumberStr(
    UBYTE *pinyin_str,
    PINYIN_IME_SIZE_TYPE pinyin_str_len,
    UBYTE *number_str )
{
    PINYIN_IME_SIZE_TYPE pinyin_str_position = 0;

    /* Sanity checks */
    if ( ( pinyin_str == NULL ) ||
        ( pinyin_str_len == 0 ) ||
        ( number_str == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Convert each char in string into digits */
    for ( pinyin_str_position = 0;
        pinyin_str_position < pinyin_str_len;
        pinyin_str_position++ )
    {
        /* pinyin_str must be composed of only lower case letters */
        if ( pinyin_str[ pinyin_str_position ] < PINYIN_DB_FILE_VALID_PINYIN_CHAR_MIN ||
            pinyin_str[ pinyin_str_position ] > PINYIN_DB_FILE_VALID_PINYIN_CHAR_MAX )
        {
            return ( PINYIN_IME_STATUS_INVALID_ARG );
        }

        switch( pinyin_str[ pinyin_str_position ] )
        {
        case 'a': case 'b': case 'c':               number_str[ pinyin_str_position ] = '2'; break;
        case 'd': case 'e': case 'f':               number_str[ pinyin_str_position ] = '3'; break;
        case 'g': case 'h': case 'i':               number_str[ pinyin_str_position ] = '4'; break;
        case 'j': case 'k': case 'l':               number_str[ pinyin_str_position ] = '5'; break;
        case 'm': case 'n': case 'o':               number_str[ pinyin_str_position ] = '6'; break;
        case 'p': case 'q': case 'r': case 's':     number_str[ pinyin_str_position ] = '7'; break;
        case 't': case 'u': case 'v':               number_str[ pinyin_str_position ] = '8'; break; /* Actually 'v' should not appear in Pinyin string */
        case 'w': case 'x': case 'y': case 'z':     number_str[ pinyin_str_position ] = '9'; break;
        default:                                                                             break;
        }
    }

    return ( PINYIN_IME_STATUS_OK );
}

static PINYIN_IME_STATUS PinyinAPI_OutputAllCandidates(
    PINYIN_IME_TRIE_TREE_NODE *trie_node,
    void *args )
{
    PINYIN_IME_CANDIDATE_NODE *candidate_node;
    PINYIN_IME_SIZE_TYPE pinyin_string_pos = 0;
    BOOLEAN is_pinyin_string_found = FALSE;
    PINYIN_IME_TRAVERSE_TRIE_TREE_NODE_ARGS *params;

    if ( ( args == NULL ) ||
         ( trie_node == PINYIN_IME_INVALID_NODE ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinAPI_OutputAllCandidates()"));

    params = ( PINYIN_IME_TRAVERSE_TRIE_TREE_NODE_ARGS* )args;

    candidate_node = trie_node->candidate_nodes;

    while ( candidate_node != PINYIN_IME_INVALID_NODE )
    {
        EPGE_PINYIN_DBG(( "[PINYIN][INFO] Pinyin string:%s\n", candidate_node->pinyin_str ));
        for ( pinyin_string_pos = 0;
              pinyin_string_pos < ( *( params->possible_pinyin_string_count ) );
              pinyin_string_pos++ )
        {
            if ( memcmp( candidate_node->pinyin_str,
                    params->possible_pinyin_strings[ pinyin_string_pos ],
                    params->number_string_len ) == PINYIN_IME_STATUS_OK )
            {
                is_pinyin_string_found = TRUE;
                break;
            }
        }

        if ( is_pinyin_string_found == FALSE )
        {
            memcpy( params->possible_pinyin_strings[ *( params->possible_pinyin_string_count ) ],
                candidate_node->pinyin_str,
                params->number_string_len );
            EPGE_PINYIN_DBG(( "[PINYIN][INFO] Pinyin prefix appended to buffer end: %s\n", candidate_node->pinyin_str ));
            params->possible_pinyin_strings[ *( params->possible_pinyin_string_count ) ][params->number_string_len] = 0;

            ( *( params->possible_pinyin_string_count ) )++;
        }

        candidate_node = PinyinTrie_GetNextCandidatesNode( candidate_node );
        is_pinyin_string_found = FALSE;
    }

    EPGE_EXIT_DBG(("[PINYIN][ENTRY] PinyinAPI_OutputAllCandidates()"));

    return ( PINYIN_IME_STATUS_OK );

}

static PINYIN_IME_STATUS PinyinAPI_GetPossiblePinyinStrings(
    PINYIN_IME_SIZE_TYPE number_string_len,
    PINYIN_IME_TRIE_TREE_NODE *trie_node_current,
    UBYTE **possible_pinyin_strings,
    PINYIN_IME_SIZE_TYPE *possible_pinyin_string_count )
{
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_END;
    PINYIN_IME_TRAVERSE_TRIE_TREE_NODE_ARGS args;

    if ( ( trie_node_current == PINYIN_IME_INVALID_NODE ) ||
         ( possible_pinyin_strings == NULL ) ||
         ( possible_pinyin_string_count == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    *possible_pinyin_string_count = 0;

    args.number_string_len = number_string_len;
    args.possible_pinyin_strings = possible_pinyin_strings;
    args.possible_pinyin_string_count = possible_pinyin_string_count;

    status = PinyinTrie_TraverseTrieTreeFromNode(
        trie_node_current,
        PinyinAPI_OutputAllCandidates,
        &args );

    return ( status );
}


/*****************************************************************************/
/* Function: ENGAPIPinyinIMEInputNumber                                      */
/*                                                                           */
/* Description: Get pinyin string candidates from number string.             */
/*                This number string is the sequence of key presses from RC  */
/*                                                                           */
/* Returns:                                                                  */
/*   PINYIN_IME_STATUS_OK  : Function returned successfully                  */
/*   PINYIN_IME_STATUS_INTERNAL_ERR  : Internal errors occured. May be       */
/*                                       caused by corruption of internal    */
/*                                       data structures                     */
/*   PINYIN_IME_STATUS_INVALID_ARG  :  Some of input arguments are invalid   */
/*   PINYIN_IME_STATUS_NO_CANDIDATES:  No pinyin candidates could be given.  */
/*                                       This return status means that input */
/*                                       cannot make a valid pinyin string   */
/* Parameters:                                                               */
/*      number_str          : sequence of key press on RC                    */
/*      number_str_len      : string length of number_str                    */
/*      pinyin_str_array    : buffer to store pinyin strings returned        */
/*      pinyin_str_count    : As input, it means bytes of buffer allocated   */
/*                              by caller; as output it means number of      */
/*                              pinyin strings returned                      */
/*                                                                           */
/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputNumber(
    UBYTE *number_str,
    PINYIN_IME_SIZE_TYPE number_str_len,
    UBYTE **pinyin_str_array,
    PINYIN_IME_SIZE_TYPE *pinyin_str_count )
{
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;
    PINYIN_IME_TRIE_TREE_NODE **trie_tree_node_array = NULL;
    PINYIN_IME_CANDIDATE_NODE **candidate_node_array = NULL;
    PINYIN_IME_SIZE_TYPE trie_tree_node_count = 0;
    PINYIN_IME_SIZE_TYPE number_str_position = 0;
    PINYIN_IME_STAT_INFO pinyin_ime_stat_info;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] ENGAPIPinyinIMEInputNumber()"));

    do
    {
        /* Sanity checks */
        if ( ( pinyin_str_count == NULL ) ||
            ( pinyin_str_array == NULL ) ||
            ( number_str_len == 0 ) ||
            ( number_str == NULL ) ||
            ( number_str_len > PINYIN_MAX_INPUT_LEN ) )
        {
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputNumber(): Invalid arguments"));
            status = PINYIN_IME_STATUS_INVALID_ARG;
            break;
        }

        if ( PinyinTrie_IsPinyinTrieInitialized() == FALSE )
        {
            return ( PINYIN_IME_STATUS_INIT_ERR );
        }

        /* safety checks: application must allocate enough space for results */
        ENGAPIPinyinIMEGetInformation( &pinyin_ime_stat_info );

        if ( ( *pinyin_str_count ) <
            ( pinyin_ime_stat_info.max_pinyin_cnt_for_each_num_str ) *
            ( pinyin_ime_stat_info.max_pinyin_str_len + 1 ) )
        {
            /* Must allocate more than (max length of pinyin string) *
              (max number of pinyin string for each number string) */
            EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputNumber(): buffer size too small: %d bytes needed",
            	( pinyin_ime_stat_info.max_pinyin_cnt_for_each_num_str ) * ( pinyin_ime_stat_info.max_pinyin_str_len + 1 ) ));
			status = PINYIN_IME_STATUS_INVALID_ARG;
            break;
        }

        *pinyin_str_count = 0;

        /* Allocate memory for trie tree node array. This array will store
           all return nodes(pointers) from PinyinTrie_GetTrieNodesFromInput() */
        status = PinyinOS_MemoryAlloc(
            ( sizeof( PINYIN_IME_TRIE_TREE_NODE * ) * PINYIN_MAX_TRIE_NODES_RETURN ),
            (void **)&trie_tree_node_array );

        if ( status != PINYIN_IME_STATUS_OK )
        {
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputNumber(): Memory allocation failed - 1"));
            break;
        }

        /* Allocate memory for candidate node array. This array will store
           all candidates returned by PinyinTrie_GetCandidateNodesFromTrieNode(). */
        status = PinyinOS_MemoryAlloc(
            ( sizeof( PINYIN_IME_CANDIDATE_NODE * ) * ( pinyin_ime_stat_info.max_chinese_chars_str_len ) ),
            (void **)&candidate_node_array );

        if ( status != PINYIN_IME_STATUS_OK )
        {
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputNumber(): Memory allocation failed - 2"));
            break;
        }

        /* Validity checks */
        for ( number_str_position = 0;
            number_str_position < number_str_len;
            number_str_position++ )
        {
            /* Each character in number_str must be digits from 2 to 9 */
            /* Digit 0 and 1 are not used in T9 Pinyin IME */
            if ( ( number_str[ number_str_position ] < PINYIN_VALID_T9_NUM_KEY_MIN ) ||
                ( number_str[ number_str_position ] > PINYIN_VALID_T9_NUM_KEY_MAX ) )
            {
				EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputNumber(): Number string contains invalid chars"));
                status = PINYIN_IME_STATUS_INVALID_ARG;
            }
        }

        if ( status != PINYIN_IME_STATUS_OK )
        {
            break;
        }

        /* Get pinyin nodes from trie tree */
        status = PinyinTrie_GetTrieNodesFromInput(
            number_str,
            number_str_len,
            trie_tree_node_array,
            &trie_tree_node_count );

        if ( status != PINYIN_IME_STATUS_OK )
        {
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputNumber(): PinyinTrie_GetTrieNodesFromInput() returned error"));
            break;
        }

        /* If input contains invalid input, then PinyinTrie_GetTrieNodesFromInput() will get no trie nodes */
        if ( trie_tree_node_count > 0 )
        {
            PINYIN_IME_SIZE_TYPE effective_str_len = 0;

            /* Only check the valid part of number string */
            if ( ( trie_tree_node_array[0]->candidate_nodes != PINYIN_IME_INVALID_NODE ) &&
                ( trie_tree_node_array[0]->candidate_nodes->pinyin_str_len > 0 ) )
            {
                effective_str_len = trie_tree_node_array[0]->candidate_nodes->pinyin_str_len;
            }
            else
            {
                if ( trie_tree_node_count == 1 )
                {
                    /* Incomplete pinyin */
                    effective_str_len = number_str_len;
                }
                else
                {
                    /* Multiple trie nodes returned */
                    PinyinTrie_GetNodeDepth(
                        trie_tree_node_array[0],
                        &effective_str_len );
                }
            }

            status = PinyinAPI_GetPossiblePinyinStrings(
                effective_str_len,
                trie_tree_node_array[0],
                pinyin_str_array,
                pinyin_str_count );

            /* Even no possible pinyin strings */
            if ( pinyin_str_count == 0 )
            {
                status = PINYIN_IME_STATUS_NO_CANDIDATES;
            }

        }

    } while (0);

    /* Release memory */
    if ( trie_tree_node_array != NULL )
    {
        PinyinOS_MemoryFree( trie_tree_node_array );
        trie_tree_node_array = NULL;
    }

    if ( candidate_node_array != NULL )
    {
        PinyinOS_MemoryFree( candidate_node_array );
        candidate_node_array = NULL;
    }

	EPGE_EXIT_DBG(("[PINYIN][EXIT] ENGAPIPinyinIMEInputNumber()"));

    return status;
}

/*****************************************************************************/
/* Function: ENGAPIPinyinIMEInputPinyin                                      */
/*                                                                           */
/* Description: Get Chinese candidates as a string(UTF8) from pinyin string. */
/*                                                                           */
/* Returns:                                                                  */
/*   PINYIN_IME_STATUS_OK  : Function returned successfully                  */
/*   PINYIN_IME_STATUS_INTERNAL_ERR  : Internal errors occured. May be       */
/*                                       caused by corruption of internal    */
/*                                       data structures                     */
/*   PINYIN_IME_STATUS_INVALID_ARG  :  Some of input arguments are invalid   */
/*   PINYIN_IME_STATUS_NO_CANDIDATES:  No Chinese candidates could be given. */
/*                                       This return status means that no    */
/*                                       Chinese characters are associated   */
/*                                       to input pinyin string              */
/* Parameters:                                                               */
/*      pinyin_str          : pinyin string as input                         */
/*      pinyin_str_len      : string length of pinyin_str                    */
/*      chinese_candidate_str    : buffer to store returned Chinese          */
/*                                   candidate characters                    */
/*      chinese_candidates_str_len    : As input, it means bytes of buffer   */
/*                                        allocated by caller;               */
/*                                      As output it means number of bytes   */
/*                                        returned                           */
/*                                                                           */
/*****************************************************************************/
PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputPinyin(
    UBYTE *pinyin_str,
    PINYIN_IME_SIZE_TYPE pinyin_str_len,
    UBYTE *chinese_candidates_str,
    PINYIN_IME_SIZE_TYPE *chinese_candidates_str_len )
{
    PINYIN_IME_TRIE_TREE_NODE **trie_tree_node_array = NULL;
    PINYIN_IME_CANDIDATE_NODE **candidate_node_array = NULL;
    PINYIN_IME_SIZE_TYPE candidate_node_count = 0;
    PINYIN_IME_SIZE_TYPE trie_tree_node_count = 0;
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;
    UBYTE number_str[PINYIN_MAX_INPUT_LEN];
    PINYIN_IME_STAT_INFO pinyin_ime_stat_info;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY]ENGAPIPinyinIMEInputPinyin"));

    do
    {
        /* Sanity checks */
        if ( ( pinyin_str == NULL ) ||
            ( chinese_candidates_str == NULL ) ||
            ( chinese_candidates_str_len == NULL ) ||
            ( pinyin_str_len == 0 ) ||
            ( pinyin_str_len > PINYIN_MAX_INPUT_LEN ) )
        {
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputPinyin(): Invalid arguments"));
            status = PINYIN_IME_STATUS_INVALID_ARG ;
            break;
        }

        if ( PinyinTrie_IsPinyinTrieInitialized() == FALSE )
        {
            return ( PINYIN_IME_STATUS_INIT_ERR );
        }

        /* Safety checks */
        ENGAPIPinyinIMEGetInformation( &pinyin_ime_stat_info );

        if ( ( *chinese_candidates_str_len ) <
            ( pinyin_ime_stat_info.max_chinese_chars_str_len + 1 ) )
        {
            /* Buffer size must be larger than maximum length of candidate
               strings in current dictionary */
            EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputPinyin(): buffer size too small: %d bytes needed",
            	( pinyin_ime_stat_info.max_chinese_chars_str_len + 1 ) ) );
            status = PINYIN_IME_STATUS_INVALID_ARG;
            break;
        }

        /* Allocate memory for trie tree node array. This array will be used
           by PinyinTrie_GetTrieNodesFromInput(). */
        status = PinyinOS_MemoryAlloc(
            ( sizeof( PINYIN_IME_TRIE_TREE_NODE * ) * PINYIN_MAX_TRIE_NODES_RETURN ),
            (void **)&trie_tree_node_array );

        if ( status != PINYIN_IME_STATUS_OK )
        {
            EPGE_DBG( ("[PINYIN][ERROR] ENGAPIPinyinIMEInputPinyin(): Memory allocation failed - 1" ) );
            break;
        }

        /* Allocate memory for candidate node array. This array will be used by
          PinyinTrie_GetCandidateNodesFromTrieNode() */
        status = PinyinOS_MemoryAlloc(
            ( sizeof( PINYIN_IME_CANDIDATE_NODE * ) * ( pinyin_ime_stat_info.max_chinese_chars_str_len ) ),
            (void **)&candidate_node_array );

        if ( status != PINYIN_IME_STATUS_OK )
        {
            EPGE_DBG( ("[PINYIN][ERROR] ENGAPIPinyinIMEInputPinyin(): Memory allocation failed - 2" ) );
			break;
		}

        *chinese_candidates_str_len = 0;

        /* Convert pinyin string to a sequence of number key press */
        /* Every trie node has a member 'number_key_value' as its key, but
           only candidate nodes store pinyin strings. So search by pinyin
           string in trie tree is not supported. Thus we have to convert
           pinyin string to number string then get trie node from trie tree*/
        memset( number_str, 0, PINYIN_MAX_INPUT_LEN );

        status = PinyinAPI_ConvertPinyin2NumberStr(
            pinyin_str,
            pinyin_str_len,
            number_str );

        /* Check if pinyin string contain invalid chars */
        if ( status != PINYIN_IME_STATUS_OK )
        {
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputPinyin(): Pinyin string contains invalid chars"));
            break;
        }

        /* Find trie node first(walk through the trie tree again...) */
        status = PinyinTrie_GetTrieNodesFromInput(
            number_str,
            pinyin_str_len,
            trie_tree_node_array,
            &trie_tree_node_count );

        if ( status != PINYIN_IME_STATUS_OK )
        {
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputPinyin(): PinyinTrie_GetTrieNodesFromInput() returned error"));
            break;
        }

        /* There must be only 1 trie nodes if this API is called using
           pinyin string chosen from the result of ENGAPIPinyinIMEInputNumber() */
        if ( trie_tree_node_count != 1 )
        {
            /* For single character input methods,
               A certain pinyin string maps to a single number key string, and
               it must map to a single trie node. NULL trie node could also be
               possible if input number string cannot map to a certain trie node. */
            EPGE_DBG(("[PINYIN][INFO] ENGAPIPinyinIMEInputPinyin(): %d trie nodes", trie_tree_node_count ));
            status = PINYIN_IME_STATUS_NO_CANDIDATES;
            break;
        }

        /* Extract its candidate nodes(for pinyin matching) */
        status = PinyinTrie_GetCandidateNodesFromTrieNode(
            trie_tree_node_array[0],
            candidate_node_array,
            &candidate_node_count );

        if ( status == PINYIN_IME_STATUS_OK )
        {
            UBYTE candidate_node_position = 0;

            if ( candidate_node_count == 0 )
            {
                /* No candidate nodes for this trie node. */
				EPGE_DBG(("[PINYIN][INFO] ENGAPIPinyinIMEInputPinyin(): no candidate nodes for trie node"));
                *chinese_candidates_str_len = 0;
                status = PINYIN_IME_STATUS_NO_CANDIDATES;
                break;
            }

            for ( candidate_node_position = 0;
                candidate_node_position < candidate_node_count;
                candidate_node_position++ )
            {
                PINYIN_IME_CANDIDATE_NODE *candidate_node = candidate_node_array[ candidate_node_position ];

                /* Match pinyin string for each candidate node */
                if ( ( candidate_node != PINYIN_IME_INVALID_NODE ) &&
                    ( candidate_node->chinese_candidates_str != NULL ) &&
                    PinyinOS_Strcmp( pinyin_str,candidate_node->pinyin_str ) == 0 )
                {
                    /* Pinyin matches. Copy candidates out. */
                    memcpy( chinese_candidates_str,
                        candidate_node->chinese_candidates_str,
                        PinyinOS_Strlen( candidate_node->chinese_candidates_str ) );

                    *chinese_candidates_str_len = PinyinOS_Strlen( candidate_node->chinese_candidates_str );

                    /* Add terminator */
                    chinese_candidates_str[ *chinese_candidates_str_len ] = '\0';
                }
            }

            if ( *chinese_candidates_str_len == 0 )
            {
                /* Candidate nodes found, but no node matches given pinyin string */
				EPGE_DBG(("[PINYIN][INFO] ENGAPIPinyinIMEInputPinyin(): Pinyin does not match candidate nodes"));
                status = PINYIN_IME_STATUS_NO_CANDIDATES;
            }
        }
		else
		{
			EPGE_DBG(("[PINYIN][ERROR] ENGAPIPinyinIMEInputPinyin(): PinyinTrie_GetCandidateNodesFromTrieNode() returned error"));
			break;
		}

    } while (0);

    /* Release memory */
    if ( trie_tree_node_array != NULL )
    {
        PinyinOS_MemoryFree( trie_tree_node_array );
        trie_tree_node_array = NULL;
    }

    if ( candidate_node_array != NULL )
    {
        PinyinOS_MemoryFree( candidate_node_array );
        candidate_node_array = NULL;
    }

	EPGE_EXIT_DBG("[PINYIN][EXIT]ENGAPIPinyinIMEInputPinyin");

    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInitPinyin( void )
{
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;
    if ( PinyinTrie_IsPinyinTrieInitialized() == TRUE )
    {
        ENGAPIPinyinIMEDestroyPinyin();
    }

    /* Build trie from dictionary file */
    status = PinyinTrie_BuildTrie( (UBYTE *)PINYIN_TRIE_DATABASE_FILE );

    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEDestroyPinyin( void )
{
    PINYIN_IME_STATUS status;

    /* Destroy trie */
    status = PinyinTrie_DestroyTrie();

    return status;
}

PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEGetInformation(
    PINYIN_IME_STAT_INFO *pinyin_stat_info )
{
    C_PINYIN_TRIE *pinyin_trie_instance = PinyinTrie_GetPinyinTrieInstance();

    if ( pinyin_stat_info == NULL )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    if ( PinyinTrie_IsPinyinTrieInitialized() == FALSE )
    {
        return ( PINYIN_IME_STATUS_INIT_ERR );
    }

    pinyin_stat_info->max_pinyin_str_len =
        pinyin_trie_instance->pinyin_trie_stat_info.max_pinyin_str_len;
    pinyin_stat_info->max_pinyin_cnt_for_each_num_str =
        pinyin_trie_instance->pinyin_trie_stat_info.max_pinyin_cnt_for_each_num_str;
    pinyin_stat_info->max_chinese_chars_str_len =
        pinyin_trie_instance->pinyin_trie_stat_info.max_chinese_chars_str_len;

    return ( PINYIN_IME_STATUS_OK );
}

#endif

