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
*  File Name           :  ChinesePinyinTrie.h                                 *
*  Author              :  Pengxiang Shu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Declaration of upper level interfaces for trie tree *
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

#ifdef FEATURE_CHINESE_INPUT_METHOD

#ifndef _CHINESE_PINYIN_IME_PYTRIE_H_
#define _CHINESE_PINYIN_IME_PYTRIE_H_

#include "ChinesePinyinCfg.h"
#include "ChinesePinyinDataStructures.h"

/* Definition of candidate nodes in Pinyin IME's trie tree */
typedef struct
{
    /* Generic purposed linked list nodes: Make CANDIDATE_NODES into
       linked lists */
    LINK_LIST_NODE              link_list_associations;
    /* Pinyin string for this PINYIN_IME_CANDIDATE_NODE */
    UBYTE                       *pinyin_str;
    /* String length of pinyin_str */
    PINYIN_IME_SIZE_TYPE        pinyin_str_len;
    /* NULL terminated Chinese candidate string(UTF8) that maps
       to pinyin_str */
    UBYTE                       *chinese_candidates_str;
} PINYIN_IME_CANDIDATE_NODE;

/* Definition of Pinyin IME's trie tree node */
typedef struct
{
    /* Generic purposed trie tree nodes to make all PINYIN_IME_TRIE_TREE_NODE
       into a trie tree */
    SIBLING_TREE_NODE           trie_tree_associations;
    /* Generic purposed linked list nodes: Used for destructor only.
       Makes all PINYIN_IME_TRIE_TREE_NODE into a linked list*/
    LINK_LIST_NODE              link_list_associations;
    /* Key value for this PINYIN_IME_TRIE_TREE_NODE. For T9 pinyin IME, this
       member stores digit values */
    UBYTE                       number_key_value;
    /* First candidate node mapped to current PINYIN_IME_TRIE_TREE_NODE */
    PINYIN_IME_CANDIDATE_NODE              *candidate_nodes;
} PINYIN_IME_TRIE_TREE_NODE;

/* Statistical data for current trie tree */
typedef struct
{
    /* Maximum length of pinyin string in current dictionary */
    PINYIN_IME_SIZE_TYPE        max_pinyin_str_len;
    /* Maximum number of pinyin strings for each number string input in 
       current dictionary */
    PINYIN_IME_SIZE_TYPE        max_pinyin_cnt_for_each_num_str;
    /* Maximum length of Chinese candidate strings for each pinyin string 
       in current dictionary */
    PINYIN_IME_SIZE_TYPE        max_chinese_chars_str_len;
} PINYIN_IME_STAT_INFO;

#ifdef EPG_PINYIN_IME_DBG
/* Used to trace memory usage */
typedef struct
{
    /* Total candidate nodes in current trie tree */
    PINYIN_IME_SIZE_TYPE        candidate_node_count_in_trie;
    /* Total trie nodes in current trie tree */
    PINYIN_IME_SIZE_TYPE        trie_tree_node_count_in_trie;
    /* Total bytes of memory used to store the trie tree */
    PINYIN_IME_SIZE_TYPE        pinyin_ime_total_memory_used;
} PINYIN_IME_MEM_DBG_INFO;
#endif

/* Definition of Pinyin IME's trie tree */
typedef struct
{
    BOOLEAN     is_pinyin_trie_initialized;
    /* Statistic into of current trie tree */
    PINYIN_IME_STAT_INFO        pinyin_trie_stat_info;
    /* Root node of current trie tree */
    PINYIN_IME_TRIE_TREE_NODE       *pinyin_trie_tree_root_node;
#ifdef EPG_PINYIN_IME_DBG
    /* Memory usage for current trie tree */
    PINYIN_IME_MEM_DBG_INFO     pinyin_ime_mem_dbg_info;
#endif
} C_PINYIN_TRIE;

/* Get the instance of Pinyin IME's trie tree */
C_PINYIN_TRIE *PinyinTrie_GetPinyinTrieInstance( void );

/* Check if IME module is successfully initialized */
BOOLEAN PinyinTrie_IsPinyinTrieInitialized( void );

PINYIN_IME_STATUS PinyinTrie_GetPossiblePinyinStrings(
    PINYIN_IME_SIZE_TYPE number_string_len,
    PINYIN_IME_TRIE_TREE_NODE *trie_node_current,
    UBYTE **possible_pinyin_strings,
    PINYIN_IME_SIZE_TYPE *possible_pinyin_string_count );

/* Build the trie tree from given pinyin dictionary file */
PINYIN_IME_STATUS PinyinTrie_BuildTrie( const UBYTE *pinyin_db_file_name );

/* Destruct the trie tree */
PINYIN_IME_STATUS PinyinTrie_DestroyTrie( void );

/* Get trie nodes from given number string(a key press sequence) */
PINYIN_IME_STATUS PinyinTrie_GetTrieNodesFromInput(
    UBYTE *number_str,
    PINYIN_IME_SIZE_TYPE number_str_len,
    PINYIN_IME_TRIE_TREE_NODE **pinyin_trie_tree_node_array,
    PINYIN_IME_SIZE_TYPE *trie_node_count );

/* Get candidate nodes from given trie node */
PINYIN_IME_STATUS PinyinTrie_GetCandidateNodesFromTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *pinyin_trie_tree_node,
    PINYIN_IME_CANDIDATE_NODE **candidate_node_array,
    PINYIN_IME_SIZE_TYPE *candidate_node_count );

#endif

#endif

