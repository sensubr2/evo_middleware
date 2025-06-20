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
*  File Name           :  ChinesePinyinTrie.c                                 *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Definitions of upper level interfaces for trie tree *
*                           of Pinyin IME module                              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:  pxshu  $$Date: Jan 30 2013 14:26:02  $    *
*                                                                             *
******************************************************************************/

#ifndef WIN32_VC
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"
#include "applog.h"
#endif

#include "ChinesePinyinCfg.h"

#include "ChinesePinyinOSSupport.h"
#include "ChinesePinyinDataStructures.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinTrieNodeOps.h"
#include "ChinesePinyinTrieFileOps.h"

#ifdef FEATURE_CHINESE_INPUT_METHOD

C_PINYIN_TRIE g_pinyin_trie =
{
    FALSE,

    /* Statistic data for current trie tree/dictionary file */
    {
        0,
        0,
        0,
    },

    /* Root trie tree node */
    PINYIN_IME_INVALID_NODE,

    /* Memory usage trace data */
#ifdef EPG_PINYIN_IME_DBG
    {
        0,
        0,
        0,
    },
#endif
};

#ifdef EPG_PINYIN_IME_DBG
#define EPGE_DBG(param)	EPGE_PINYIN_DBG(param)
#else
#define EPGE_DBG(param)
#endif

C_PINYIN_TRIE *PinyinTrie_GetPinyinTrieInstance( void )
{
    return ( &g_pinyin_trie );
}

BOOLEAN PinyinTrie_IsPinyinTrieInitialized( void )
{
    return ( g_pinyin_trie.is_pinyin_trie_initialized );
}

PINYIN_IME_STATUS PinyinTrie_BuildTrie( 
    const UBYTE *pinyin_db_file_name )
{
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_INVALID_ARG;

    if ( g_pinyin_trie.pinyin_trie_tree_root_node == PINYIN_IME_INVALID_NODE )
    {
    
        /* member attributes */
        g_pinyin_trie.is_pinyin_trie_initialized = FALSE;

        /* 1. Create Root node: */
        if ( ( status = PinyinTrie_AllocNewTrieNode( &g_pinyin_trie.pinyin_trie_tree_root_node ) ) 
            != PINYIN_IME_STATUS_OK )
        {
            return status;
        }

        /* 2. Build TrieTree from dictionary file */
        if ( ( status = PinyinTrie_BuildTrieTree( pinyin_db_file_name ) ) 
            != PINYIN_IME_STATUS_OK )
        {
            return status;
        }
    }

    if ( status == PINYIN_IME_STATUS_OK )
    {
        /* member attributes */
        g_pinyin_trie.is_pinyin_trie_initialized = TRUE;
    }

    return status;
}

PINYIN_IME_STATUS PinyinTrie_DestroyTrie( void )
{
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_OK;
#ifdef EPG_PINYIN_IME_DBG
    PINYIN_IME_SIZE_TYPE trie_nodes_freed = 0;
	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinTrie_DestroyTrie()"));
#endif

    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node = g_pinyin_trie.pinyin_trie_tree_root_node;

    /* member attributes */
    g_pinyin_trie.is_pinyin_trie_initialized = FALSE;

    /* Free each trie node in global trie tree node list */
    while ( trie_tree_node != PINYIN_IME_INVALID_NODE )
    {
        PINYIN_IME_TRIE_TREE_NODE *next_trie_tree_node =
            PinyinTrie_GetNextTrieNode( trie_tree_node );

        status = PinyinTrie_FreeTrieNode( trie_tree_node );

        trie_tree_node = next_trie_tree_node;

#ifdef EPG_PINYIN_IME_DBG
        trie_nodes_freed++;
#endif
    }

    /* Reset the indicator of last time trie tree node allocation */
    PinyinTrie_ResetLastNode();

    g_pinyin_trie.pinyin_trie_stat_info.max_chinese_chars_str_len = 0;
    g_pinyin_trie.pinyin_trie_stat_info.max_pinyin_cnt_for_each_num_str = 0;
    g_pinyin_trie.pinyin_trie_stat_info.max_pinyin_str_len = 0;

#ifdef EPG_PINYIN_IME_DBG
    EPGE_DBG(("[INFO] %d Trie nodes freed\n", trie_nodes_freed ));
    g_pinyin_trie.pinyin_ime_mem_dbg_info.pinyin_ime_total_memory_used = 0;
#endif
    g_pinyin_trie.pinyin_trie_tree_root_node = PINYIN_IME_INVALID_NODE;

#ifdef EPG_PINYIN_IME_DBG
	EPGE_EXIT_DBG(("[PINYIN][EXIT] PinyinTrie_DestroyTrie()"));
#endif
    return status;
}

PINYIN_IME_STATUS PinyinTrie_GetTrieNodesFromInput(
    UBYTE *number_str,
    PINYIN_IME_SIZE_TYPE number_str_len,
    PINYIN_IME_TRIE_TREE_NODE **pinyin_trie_tree_node_array,
    PINYIN_IME_SIZE_TYPE *trie_node_count )
{
    /* Separates input string to groups of syllables(may be INVALID also) */
    /* Separator char(#) may appear in input string(Single char input
       method does not need this) */

    PINYIN_IME_SIZE_TYPE trie_node_array_index = 0;
    PINYIN_IME_SIZE_TYPE number_str_char_index = 0;
    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node;
    PINYIN_IME_TRIE_TREE_NODE *trie_tree_node_tmp = PINYIN_IME_INVALID_NODE;

	EPGE_ENTRY_DBG(("[PINYIN][ENTRY] PinyinTrie_GetTrieNodesFromInput()"));

    /* Sanity checks */
    if ( ( number_str == NULL ) ||
        ( number_str_len == 0 ) ||
        ( pinyin_trie_tree_node_array == NULL ) ||
        ( trie_node_count == NULL ) )
    {
		EPGE_DBG(("[PINYIN][ERROR] PinyinTrie_GetTrieNodesFromInput(): Invalid arguments"));
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Walk through the trie tree from root node. */
    trie_tree_node = g_pinyin_trie.pinyin_trie_tree_root_node;

    /* Search for TrieNode by each number in input string */
    for ( number_str_char_index = 0;
        number_str_char_index < number_str_len;
        number_str_char_index++ )
    {
        /* Is this char separator? */
        if ( number_str[ number_str_char_index ] == PINYIN_TRIE_SEPARATOR_CHAR )
        {
            /* Separator char encountered. Force to split a syllabus at current position */
            /* A syllabus found */
            pinyin_trie_tree_node_array[trie_node_array_index++] = trie_tree_node_tmp;
            ( *trie_node_count )++;

            /* Search from root again */
            trie_tree_node = trie_tree_node_tmp =
                g_pinyin_trie.pinyin_trie_tree_root_node;

            continue;
        }

        /* Initial: Level down(root node does not contain any data) */
        trie_tree_node_tmp = PinyinTrie_GetLeftChildNode( trie_tree_node );

        /* trie_tree_node has child nodes */
        if ( trie_tree_node_tmp != PINYIN_IME_INVALID_NODE )
        {
            /* Walk through tree from this node */
            trie_tree_node = trie_tree_node_tmp;

            /* Search for a sibling mode matching current digit value */
            trie_tree_node_tmp = PinyinTrie_GetSiblingNodeByKeyValue(
                                    trie_tree_node,
                                    number_str[ number_str_char_index ] );

            if ( trie_tree_node_tmp != PINYIN_IME_INVALID_NODE )
            {
                /* Sibling node containing current digit value found */
                trie_tree_node = trie_tree_node_tmp;
            }
            else
            {
                /* No matches found. Have to search from to root again. */
                /* A syllabus found: Split previous numbers into a syllabus
                  (may be invalid also) */
                pinyin_trie_tree_node_array[trie_node_array_index++] =
                    PinyinTrie_GetParentNode( trie_tree_node );
                ( *trie_node_count )++;

                /* When to revert a char?
                   Once current position is not at 1st level, revert a char.
                   If current position is at root node, just throw this digit out as
                   a syllabus(INVALID_SYLLABUS) */
                if ( PinyinTrie_GetParentNode( trie_tree_node ) != g_pinyin_trie.pinyin_trie_tree_root_node )
                {
                    number_str_char_index--;
                }

                /* Search from root again since no matchings */
                trie_tree_node = g_pinyin_trie.pinyin_trie_tree_root_node;
            }
        }
        /* Current node is leaf node, and no child available for current node.
           Impossible to walk through the tree from this node, so just throw
           this node out as a syllabus(not guaranteed it would be valid) */
        else
        {
            /* A syllabus found */
            pinyin_trie_tree_node_array[trie_node_array_index++] = trie_tree_node;
            ( *trie_node_count )++;

            /* Search from root again */
            trie_tree_node = g_pinyin_trie.pinyin_trie_tree_root_node;
        }
    }

    /* Final Syllabus(may be INVALID_NODE): Last digit in number string, unable
       to walk through the tree anymore, so just throw it out as a syllabus */
    pinyin_trie_tree_node_array[trie_node_array_index++] = trie_tree_node_tmp;
    ( *trie_node_count )++;

	EPGE_DBG(("[PINYIN][INFO] PinyinTrie_GetTrieNodesFromInput(): %s mapped to %d trie nodes", number_str, *trie_node_count));

	EPGE_EXIT_DBG(("[PINYIN][EXIT] PinyinTrie_GetTrieNodesFromInput()"));

    return ( PINYIN_IME_STATUS_OK );
}

PINYIN_IME_STATUS PinyinTrie_GetCandidateNodesFromTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *pinyin_trie_tree_node,
    PINYIN_IME_CANDIDATE_NODE **candidate_node_array,
    PINYIN_IME_SIZE_TYPE *candidate_trie_node_count )
{
    PINYIN_IME_CANDIDATE_NODE *candidate_node = PINYIN_IME_INVALID_NODE;

    /* Sanity checks */
    if ( ( pinyin_trie_tree_node == NULL ) ||
        ( candidate_node_array == NULL ) ||
        ( candidate_trie_node_count == NULL ) )
    {
        return ( PINYIN_IME_STATUS_INVALID_ARG );
    }

    /* Traverse candidate nodes under given trie node */
    candidate_node = pinyin_trie_tree_node->candidate_nodes;
    *candidate_trie_node_count = 0;

    while ( candidate_node != PINYIN_IME_INVALID_NODE )
    {
        /* Insert this candidate node into array */
        candidate_node_array[ ( *candidate_trie_node_count )++ ] = candidate_node;
        candidate_node = PinyinTrie_GetNextCandidatesNode( candidate_node );
    }

    return ( PINYIN_IME_STATUS_OK );
}

#endif

