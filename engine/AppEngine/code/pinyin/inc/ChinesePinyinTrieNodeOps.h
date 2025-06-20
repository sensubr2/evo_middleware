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
*  Description         :  Declarations of functions regarding trie tree node  *
*                           and candidate node operations of Pinyin IME       *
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

#ifndef _CHINESE_PINYIN_IME_PINYIN_TRIE_NODE_OP_H_
#define _CHINESE_PINYIN_IME_PINYIN_TRIE_NODE_OP_H_

#include "ChinesePinyinTrie.h"

typedef PINYIN_IME_STATUS ( *PINYIN_IME_TRAVERSE_TRIE_TREE_NODE_HANDLER )( 
    PINYIN_IME_TRIE_TREE_NODE *trie_node,
    void *args );

/* Traverse the trie tree from given trie node and call handler on each trie node on path */
PINYIN_IME_STATUS PinyinTrie_TraverseTrieTreeFromNode(
    PINYIN_IME_TRIE_TREE_NODE *from_this_node,
    PINYIN_IME_TRAVERSE_TRIE_TREE_NODE_HANDLER traverse_trie_tree_node_handler,
    void *args );

/* Get node depth(on nth level of trie tree )*/
PINYIN_IME_STATUS PinyinTrie_GetNodeDepth(
    PINYIN_IME_TRIE_TREE_NODE *from_this_node,
    PINYIN_IME_SIZE_TYPE *node_depth );

/* Create a new trie node and initialize all members */
PINYIN_IME_STATUS PinyinTrie_AllocNewTrieNode(
    PINYIN_IME_TRIE_TREE_NODE **new_memory_block );

/* Create a new candidate node and initialize all members */
PINYIN_IME_STATUS PinyinTrie_AllocNewCandidateNode(
    PINYIN_IME_CANDIDATE_NODE **new_memory_block );

/* Free a trie node and its all candidate nodes */
PINYIN_IME_STATUS PinyinTrie_FreeTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node );

/* Free a candidate node */
PINYIN_IME_STATUS PinyinTrie_FreeCandidateNode(
    PINYIN_IME_CANDIDATE_NODE *current_node );

/* Reset the indicator of last allocated trie tree nodes.
   Used for trie tree destruction. */
void PinyinTrie_ResetLastNode( void );

/* Get next sibling trie node */
PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetNextSiblingNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node );

/* Get a sibling node from given node by key value(digits for T9 IMEs) */
PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetSiblingNodeByKeyValue(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    UBYTE value );

/* Get left-most child node for given trie tree node */
PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetLeftChildNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node );

/* Get parent node from given trie tree node */
PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetParentNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node );

/* Get next trie node from the global trie tree node list */
PINYIN_IME_TRIE_TREE_NODE *PinyinTrie_GetNextTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node );

/* Set next trie node from the global trie tree node list */
PINYIN_IME_STATUS PinyinTrie_SetNextTrieNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *next_node );

/* Set left-most child for given trie tree node */
PINYIN_IME_STATUS PinyinTrie_SetLeftChildNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *left_child_node );

/* Set parent node */
PINYIN_IME_STATUS PinyinTrie_SetParentNode(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *parent_node );

/* Insert a sibling after given trie tree node */
PINYIN_IME_STATUS PinyinTrie_InsertSiblingNodeAt(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *insert_after_this_node );

/* Insert a sibling node after last sibling node of given trie tree node */
PINYIN_IME_STATUS PinyinTrie_InsertSiblingNodeAtLastPos(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    PINYIN_IME_TRIE_TREE_NODE *node_to_insert_at_list_end );

/* Get next candidate node from given candidate node */
PINYIN_IME_CANDIDATE_NODE *PinyinTrie_GetNextCandidatesNode(
    PINYIN_IME_CANDIDATE_NODE *current_node );

/* Get a candidate node according to given value(for Pinyin IME it's pinyin string) */
PINYIN_IME_CANDIDATE_NODE *PinyinTrie_GetCandidatesNodeByValue(
    PINYIN_IME_TRIE_TREE_NODE *current_node,
    UBYTE *value_str,
    PINYIN_IME_SIZE_TYPE section_length );

/* Insert a candidate node after a given candidate node */
PINYIN_IME_STATUS PinyinTrie_InsertCandidateNodeAt(
    PINYIN_IME_CANDIDATE_NODE *current_node,
    PINYIN_IME_CANDIDATE_NODE *insert_after_this_node );

/* Insert a candidate node to the end of a candidate node list */
PINYIN_IME_STATUS PinyinTrie_InsertCandidateNodeAtLastPos(
    PINYIN_IME_CANDIDATE_NODE *current_node,
    PINYIN_IME_CANDIDATE_NODE *node_to_insert_at_list_end );

/* Get the number of candiate nodes associated to given trie tree node */
PINYIN_IME_SIZE_TYPE PinyinTrie_GetCandidateNodeCount(
    PINYIN_IME_TRIE_TREE_NODE *current_node );

#endif

#endif

