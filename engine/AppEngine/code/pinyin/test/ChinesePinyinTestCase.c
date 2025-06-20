#include "ChinesePinyinTestCase.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinTrieNodeOps.h"
#include "ChinesePinyinTrieFileOps.h"
#include "ChinesePinyinAPI.h"


void PinyinIME_TestCase_DS_TrieNode_SanityTests(void)
{
    // Test TrieNode Operations
    SIBLING_TREE_NODE oTestNode1;
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_OK;

    oTestNode1.left_child_node = PINYIN_IME_INVALID_NODE;
    oTestNode1.parent_node = PINYIN_IME_INVALID_NODE;
    oTestNode1.right_sibling_node = PINYIN_IME_INVALID_NODE;

    // Add NULL node to oTestNode as its parent/sibling/children
    status = PinyinDS_SetParentTrieNode( PINYIN_IME_INVALID_NODE, &oTestNode1 );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
    CU_ASSERT_EQUAL( oTestNode1.left_child_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.parent_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.right_sibling_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNode1 ), &(oTestNode1) );
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );

    status = PinyinDS_SetLeftChildTrieNode( PINYIN_IME_INVALID_NODE, &oTestNode1 );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
    CU_ASSERT_EQUAL( oTestNode1.left_child_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.parent_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.right_sibling_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNode1 ), &(oTestNode1) );
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );

    status = PinyinDS_InsertTrieNodeAsSibling( PINYIN_IME_INVALID_NODE, &oTestNode1 );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
    CU_ASSERT_EQUAL( oTestNode1.left_child_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.parent_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.right_sibling_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNode1 ), &(oTestNode1) );
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );

    // Add some node to NULL as its parent/sibling/children
    status = PinyinDS_SetParentTrieNode( &oTestNode1, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
    CU_ASSERT_EQUAL( oTestNode1.left_child_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.parent_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.right_sibling_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNode1 ), &(oTestNode1) );
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );

    status = PinyinDS_SetLeftChildTrieNode( &oTestNode1, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
    CU_ASSERT_EQUAL( oTestNode1.left_child_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.parent_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNode1 ), &(oTestNode1) );
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.right_sibling_node, PINYIN_IME_INVALID_NODE );

    status = PinyinDS_InsertTrieNodeAsSibling( &oTestNode1, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
    CU_ASSERT_EQUAL( oTestNode1.left_child_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.parent_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( oTestNode1.right_sibling_node, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNode1 ), &(oTestNode1) );
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNode1 ), PINYIN_IME_INVALID_NODE );

    // Both NULL param to these interfaces
    status = PinyinDS_SetParentTrieNode( PINYIN_IME_INVALID_NODE, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

    status = PinyinDS_SetLeftChildTrieNode( PINYIN_IME_INVALID_NODE, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

    status = PinyinDS_InsertTrieNodeAsSibling( PINYIN_IME_INVALID_NODE, PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

    // Get parent/child/sibling/last sibling from NULL
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( PINYIN_IME_INVALID_NODE ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( PINYIN_IME_INVALID_NODE ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( PINYIN_IME_INVALID_NODE ), PINYIN_IME_INVALID_NODE );
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( PINYIN_IME_INVALID_NODE ), PINYIN_IME_INVALID_NODE );

}

void PinyinIME_TestCase_DS_TrieNode_OperationalTests(void)
{
	// Test TrieNode Operations
	SIBLING_TREE_NODE oTestNodes[10];
	PINYIN_IME_STATUS status = PINYIN_IME_STATUS_OK;
	PINYIN_IME_SIZE_TYPE i = 0;

	for ( i = 0; i < 10; i++ )
	{
		PinyinDS_InitializeTrieNode( &oTestNodes[i] );
		//oTestNodes[i].number_key_value = i;
	}

	// Regular case: Associate oTestNodes[1] to oTestNodes[0] as its parent
	status = PinyinDS_SetParentTrieNode( &oTestNodes[1], &oTestNodes[0] );
	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
	CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[0] ), &oTestNodes[1] ); // Node[0]'s parent is Node[1]

    // Regular case: Associate oTestNodes[0] to oTestNodes[1] as its First child
    status = PinyinDS_SetLeftChildTrieNode( &oTestNodes[1], &oTestNodes[0] );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNodes[1] ), &oTestNodes[0] ); // Node[1]'s First child is Node[0]
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[0] ), &oTestNodes[1] ); // Node[0]'s parent is Node[1]
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNodes[0] ), &oTestNodes[0] ); // Node[0]'s last sibling is still Node[0]

    // Regular case: Associate oTestNodes[2] to oTestNodes[0] as its sibling
    status = PinyinDS_InsertTrieNodeAsSibling( &oTestNodes[2], &oTestNodes[0] );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNodes[0] ), &oTestNodes[2] ); // Node[0]'s last sibling is Node[2]
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNodes[0] ), &oTestNodes[2] ); // Node[0]'s next sibling is still Node[2]

    // Regular case: Associate oTestNodes[1] to oTestNodes[2] as its parent
    status = PinyinDS_SetParentTrieNode( &oTestNodes[1], &oTestNodes[2] );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNodes[1] ), &oTestNodes[0] ); // Node[1]'s First child is Node[0]
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[0] ), &oTestNodes[1] ); // Node[0]'s parent is Node[1]
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[2] ), &oTestNodes[1] );    // Node[2]'s parent is Node[1]

    // Regular case: Associate oTestNodes[3] to oTestNodes[0] as its sibling
    status = PinyinDS_InsertTrieNodeAsSibling( &oTestNodes[3], &oTestNodes[0] );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNodes[0] ), &oTestNodes[2] ); // Node[0]'s last sibling is Node[2]
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNodes[0] ), &oTestNodes[3] ); // Node[0]'s next sibling is Node[3]
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNodes[3] ), &oTestNodes[2] ); // Node[3]'s next sibling is Node[2]

    // Regular case: Associate oTestNodes[4] to oTestNodes[3] as its sibling
    status = PinyinDS_InsertTrieNodeAsSibling( &oTestNodes[4], &oTestNodes[3] );
    CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
    CU_ASSERT_EQUAL( PinyinDS_GetLastSiblingTrieNode( &oTestNodes[0] ), &oTestNodes[2] ); // Node[0]'s last sibling is Node[2]
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNodes[0] ), &oTestNodes[3] ); // Node[0]'s next sibling is Node[3]
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNodes[3] ), &oTestNodes[4] ); // Node[3]'s next sibling is Node[4]
    CU_ASSERT_EQUAL( PinyinDS_GetNextSiblingTrieNode( &oTestNodes[4] ), &oTestNodes[2] ); // Node[4]'s next sibling is Node[2]
    CU_ASSERT_EQUAL( PinyinDS_GetLeftChildTrieNode( &oTestNodes[1] ), &oTestNodes[0] ); // Node[1]'s first child is Node[0]
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[0] ), &oTestNodes[1] ); // Node[0]'s parent is Node[1]
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[2] ), &oTestNodes[1] ); // Node[2]'s parent is Node[1]
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[3] ), PINYIN_IME_INVALID_NODE ); // Node[3] doesn't have a parent yet
    CU_ASSERT_EQUAL( PinyinDS_GetParentTrieNode( &oTestNodes[4] ), PINYIN_IME_INVALID_NODE ); // Node[4] doesn't have a parent yet

}

void PinyinIME_TestCase_DS_LinkList_SanityTests(void)
{
	LINK_LIST_NODE oTestNodes[10];
	PINYIN_IME_STATUS status = PINYIN_IME_STATUS_OK;

	PinyinDS_InitializeListNode( &oTestNodes[0] );

	// Add NULL node to oTestNodes[0]
	status = PinyinDS_InsertListNodeAt( PINYIN_IME_INVALID_NODE, &oTestNodes[0] );
	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[0] ), PINYIN_IME_INVALID_NODE );

	// Add oTestNodes[0] to NULL
	status = PinyinDS_InsertListNodeAt( &oTestNodes[0], PINYIN_IME_INVALID_NODE );
	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[0] ), PINYIN_IME_INVALID_NODE );

	// Add NULL to NULL
	status = PinyinDS_InsertListNodeAt( PINYIN_IME_INVALID_NODE, PINYIN_IME_INVALID_NODE );
	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[0] ), PINYIN_IME_INVALID_NODE );

	// Get Next Node from NULL
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( PINYIN_IME_INVALID_NODE ), PINYIN_IME_INVALID_NODE );
}

void PinyinIME_TestCase_DS_LinkList_OperationalTests(void)
{
	LINK_LIST_NODE oTestNodes[10];
	PINYIN_IME_STATUS status = PINYIN_IME_STATUS_OK;
	PINYIN_IME_SIZE_TYPE i = 0;

	for ( i = 0; i < 10; i++ )
	{
		PinyinDS_InitializeListNode( &oTestNodes[i] );
	}

	// Regular case: oTestNodes[0] has no 'next' nodes
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[0] ), PINYIN_IME_INVALID_NODE );

	// Regular case: Associate oTestNodes[1] as next node of oTestNodes[0]
	status = PinyinDS_InsertListNodeAt( &oTestNodes[1], &oTestNodes[0] );
	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[0] ), &oTestNodes[1] ); // oTestNodes[0]'s next node is oTestNodes[1]
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[1] ), PINYIN_IME_INVALID_NODE ); // oTestNodes[1]'s next node is NULL

	// Regular case: Associate oTestNodes[2] as next node of oTestNodes[1]
	status = PinyinDS_InsertListNodeAt( &oTestNodes[2], &oTestNodes[1] );
	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[0] ), &oTestNodes[1] ); // oTestNodes[0]'s next node is oTestNodes[1]
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[1] ), &oTestNodes[2] ); // oTestNodes[1]'s next node is oTestNodes[2]
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[2] ), PINYIN_IME_INVALID_NODE ); // oTestNodes[2]'s next node is NULL

	// Regular case: Associate oTestNodes[3] as next node of oTestNodes[1]
	status = PinyinDS_InsertListNodeAt( &oTestNodes[3], &oTestNodes[1] );
	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_OK );
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[0] ), &oTestNodes[1] ); // oTestNodes[0]'s next node is oTestNodes[1]
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[1] ), &oTestNodes[3] ); // oTestNodes[1]'s next node is oTestNodes[3]
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[3] ), &oTestNodes[2] ); // oTestNodes[3]'s next node is oTestNodes[2]
	CU_ASSERT_EQUAL( PinyinDS_GetNextListNode( &oTestNodes[2] ), PINYIN_IME_INVALID_NODE ); // oTestNodes[2]'s next node is NULL

}

void PinyinIME_TestCase_Trie_SanityTests(void)
{
	PINYIN_IME_STATUS iStat;
	PINYIN_IME_TRIE_TREE_NODE *pinyin_trie_tree_node, *pRootNode;
	PINYIN_IME_CANDIDATE_NODE *pCandidatesNode;
	iStat = PinyinTrie_DestroyTrie();

	// Sanity case: Test BuildTrie() interface with invalid files
	iStat = PinyinTrie_BuildTrie( PINYIN_UT_SANITY_TEST_FILE1 );
	pRootNode = PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_tree_root_node;
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_INTERNAL_ERR ); // File contains illegal data, thus return failure
	CU_ASSERT_EQUAL( pRootNode->number_key_value, 0 ); // Root node always have its key stroke char as '0'
	CU_ASSERT_EQUAL( pRootNode->candidate_nodes, NULL ); // No candidates
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.parent_node, NULL ); // No sibling/parent/children available
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.right_sibling_node, NULL );
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.left_child_node, NULL );
    CU_ASSERT_EQUAL( pRootNode->link_list_associations.next_node, NULL );

	PinyinTrie_DestroyTrie();

	// Sanity case: Test BuildTrie() interface with invalid files
	iStat = PinyinTrie_BuildTrie( PINYIN_UT_SANITY_TEST_FILE2 );
	pRootNode = PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_tree_root_node;
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_INTERNAL_ERR ); // File contains illegal data, thus return failure
	CU_ASSERT_EQUAL( pRootNode->number_key_value, 0 ); // Root node always have its key stroke char as '0'
	CU_ASSERT_EQUAL( pRootNode->candidate_nodes, NULL ); // No candidates
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.parent_node, NULL ); // No sibling/parent/children available
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.right_sibling_node, NULL );
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.left_child_node, NULL );
    CU_ASSERT_EQUAL( pRootNode->link_list_associations.next_node, NULL );

	PinyinTrie_DestroyTrie();

	// Sanity case: Test BuildTrie() interface with invalid files
	iStat = PinyinTrie_BuildTrie( PINYIN_UT_SANITY_TEST_FILE3 );
	pRootNode = PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_tree_root_node;
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_INTERNAL_ERR ); // File contains illegal data, thus return failure
	CU_ASSERT_EQUAL( pRootNode->number_key_value, 0 ); // Root node always have its key stroke char as '0'
	CU_ASSERT_EQUAL( pRootNode->candidate_nodes, NULL ); // No candidates
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.parent_node, NULL ); // No Parents for root node
    CU_ASSERT_NOT_EQUAL( pRootNode->trie_tree_associations.left_child_node, NULL ); // Left children available
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.right_sibling_node, NULL ); // No right siblings
    CU_ASSERT_NOT_EQUAL( pRootNode->link_list_associations.next_node, NULL ); // Next node available

    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pRootNode );  // Get node '2'
	CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '2' ); // Node value = 2
	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, &pRootNode->trie_tree_associations ); // Parent Node: root node
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // No children
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // Right sibling available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // Next node available

	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->pinyin_str, "a", 1 ), 0 ); // Candidates under node '2': PinyinStr = "a"
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->chinese_candidates_str, "我你�?", 6 ), 0 );

    pinyin_trie_tree_node = PinyinTrie_GetNextSiblingNode( pinyin_trie_tree_node ); // Get Node '3'
	CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '3' ); // Node value = 3
	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, &pRootNode->trie_tree_associations ); // Parent Node: root node
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // No children
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // No Right siblings
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // No Next nodes

	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->pinyin_str, "b", 1 ), 0 ); // Candidates under node '2': PinyinStr = "b"
	CU_ASSERT_EQUAL( pCandidatesNode->chinese_candidates_str, NULL ); // No candidate Chars available

    CU_ASSERT_EQUAL( PinyinTrie_GetNextSiblingNode( pinyin_trie_tree_node ), NULL ); // No next siblings.

	PinyinTrie_DestroyTrie();
}

void PinyinIME_TestCase_Trie_WhiteBoxTests(void)
{
	PINYIN_IME_STATUS iStat;
	PINYIN_IME_TRIE_TREE_NODE *pinyin_trie_tree_node, *pRootNode;
	PINYIN_IME_CANDIDATE_NODE *pCandidatesNode;

	// Regular case: Construct a tree from a file: Single candidate node under a trie node
	iStat = PinyinTrie_BuildTrie( PINYIN_UT_WHITEBOX_TEST_FILE1 );
	pRootNode = PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_tree_root_node;

	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );
	CU_ASSERT_EQUAL( pRootNode->number_key_value, 0 ); // Root node always have its key stroke char as '0'
	CU_ASSERT_EQUAL( pRootNode->candidate_nodes, NULL ); // No candidates
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.parent_node, NULL ); // No Parents for root node
    CU_ASSERT_NOT_EQUAL( pRootNode->trie_tree_associations.left_child_node, NULL ); // Left children available
    CU_ASSERT_EQUAL( pRootNode->trie_tree_associations.right_sibling_node, NULL ); // No right siblings
    CU_ASSERT_NOT_EQUAL( pRootNode->link_list_associations.next_node, NULL ); // Next node available

	// 1st level nodes under node 'Root': 2->3->4
    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pRootNode ); // Get Node '2' on 1st level
	CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '2' ); // Node value = 2
	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, &pRootNode->trie_tree_associations ); // Parent Node: root node
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // Children available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // Right sibling available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // Next node available

	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->pinyin_str, "a", 1 ), 0 ); // Candidates under node '2': PinyinStr = "a"
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->chinese_candidates_str, "我你�?", 6 ), 0 );

    pinyin_trie_tree_node = PinyinTrie_GetNextSiblingNode( pinyin_trie_tree_node ); // Get Node '3'
	CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '3' ); // Node value = 3
	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, &pRootNode->trie_tree_associations ); // Parent Node: root node
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // Children available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // Right sibling available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // Next node available

	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->pinyin_str, "b", 1 ), 0 ); // Candidates under node '3': PinyinStr = "b"
	CU_ASSERT_EQUAL( pCandidatesNode->chinese_candidates_str, NULL );

    pinyin_trie_tree_node = PinyinTrie_GetNextSiblingNode( pinyin_trie_tree_node ); // Get Node '4'
	CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '4' ); // Node value = 4
	CU_ASSERT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, &pRootNode->trie_tree_associations ); // Parent Node: root node
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // Children available
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // No Right sibling
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // Next node available
	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( pCandidatesNode, NULL ); // No candidates


	// Node 2's children: 4->NULL
    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pRootNode );
    pinyin_trie_tree_node = PinyinTrie_GetSiblingNodeByKeyValue( pinyin_trie_tree_node, '2' );

	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node, NULL );
    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pinyin_trie_tree_node );
	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node, NULL );

    CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '4' ); // Node value = 4
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, NULL ); // Parent Node: Node '2'
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // NO Children
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // No Right sibling
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // Next node available

	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->pinyin_str, "ad", 2 ), 0 ); // Candidates under node '4': PinyinStr = "ad"
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->chinese_candidates_str, "阿登省发", 8 ), 0 );

	// Node 3's children: 5->NULL
    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pRootNode );
    pinyin_trie_tree_node = PinyinTrie_GetSiblingNodeByKeyValue( pinyin_trie_tree_node, '3' );

	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node, NULL );
    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pinyin_trie_tree_node );
	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node, NULL );

    CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '5' ); // Node value = 4
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, NULL ); // Parent Node: Node '2'
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // NO Children
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // No Right sibling
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // Next node available

	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->pinyin_str, "bt", 2 ), 0 ); // Candidates under node '5': PinyinStr = "bt"
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->chinese_candidates_str, "啊是�?", 6 ), 0 );

	// Node 4's children: 6->NULL
    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pRootNode );
    pinyin_trie_tree_node = PinyinTrie_GetSiblingNodeByKeyValue( pinyin_trie_tree_node, '4' );

	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node, NULL );
    pinyin_trie_tree_node = PinyinTrie_GetLeftChildNode( pinyin_trie_tree_node );
	CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node, NULL );

    CU_ASSERT_EQUAL( pinyin_trie_tree_node->number_key_value, '6' ); // Node value = 4
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->candidate_nodes, NULL ); // Candidates available
    CU_ASSERT_NOT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.parent_node, NULL ); // Parent Node: Node '2'
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.left_child_node, NULL ); // NO Children
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->trie_tree_associations.right_sibling_node, NULL ); // No Right sibling
    CU_ASSERT_EQUAL( pinyin_trie_tree_node->link_list_associations.next_node, NULL ); // Next node available

	pCandidatesNode = pinyin_trie_tree_node->candidate_nodes;
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->pinyin_str, "gi", 2 ), 0 ); // Candidates under node '5': PinyinStr = "bt"
	CU_ASSERT_EQUAL( memcmp( pCandidatesNode->chinese_candidates_str, "啊啥东西", 8 ), 0 );

	PinyinTrie_DestroyTrie();
}

PINYIN_IME_SIZE_TYPE _my_strlen( UBYTE *string )
{
	PINYIN_IME_SIZE_TYPE ucRet = 0;
	while ( string[ ucRet ] != 0 && string[ ucRet++ ] != ' ' );

	return ( ucRet )?( ucRet - 1 ):(0);
}

void _sort_pinyin_strings_ascend( UBYTE **pszPinyinStr , PINYIN_IME_SIZE_TYPE ulPinyinStrCnt )
{
    UBYTE *pszPinyinTmp;
    PINYIN_IME_SIZE_TYPE i,j;

    if ( pszPinyinStr == NULL )
    {
        return;
    }

    for ( i = 0; i < ulPinyinStrCnt; i++ )
    {
        for ( j = i + 1; j < ulPinyinStrCnt; j++ )
        {
            int ulResult = strcmp((char *)pszPinyinStr[i], (char *)pszPinyinStr[j]);
            if (  ulResult > 0 )
            {
                // swap elements
                pszPinyinTmp = pszPinyinStr[i];
                pszPinyinStr[i] = pszPinyinStr[j];
                pszPinyinStr[j] = pszPinyinTmp;
            }
        }

    }
}


void PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API(void)
{
	FILE *pFile;
	PINYIN_IME_STATUS iStat;
	UBYTE **pszPinyinString;
	PINYIN_IME_SIZE_TYPE ucPinyinStringCnt = 50;
	PINYIN_IME_SIZE_TYPE ucCandidateStringLen = 200;
	UBYTE *chinese_candidates_str;
	PINYIN_IME_STAT_INFO pinyin_ime_stat_info;
	PINYIN_IME_SIZE_TYPE ucLastInputLen = 0;
	UBYTE szCandidatesCharCount[3];

	pFile = fopen( PINYIN_UT_BLACKBOX_DATA_FILE1 , "r");
	//fseek( pFile, 3, SEEK_SET );

	iStat = PinyinTrie_BuildTrie( PINYIN_UT_BLACKBOX_TEST_FILE1 );

	// Get stat info
	iStat = ENGAPIPinyinIMEGetInformation( &pinyin_ime_stat_info );
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

	// Alloc memory here
	iStat = PinyinOS_MemoryAlloc( pinyin_ime_stat_info.max_chinese_chars_str_len + 1, ( void ** )&chinese_candidates_str );
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

	iStat = PinyinOS_MemoryAlloc( sizeof( UBYTE * ) * pinyin_ime_stat_info.max_pinyin_cnt_for_each_num_str, ( void ** )&pszPinyinString );

	for ( ucPinyinStringCnt = 0; ucPinyinStringCnt < pinyin_ime_stat_info.max_pinyin_cnt_for_each_num_str; ucPinyinStringCnt++ )
	{
		iStat = PinyinOS_MemoryAlloc( pinyin_ime_stat_info.max_pinyin_str_len + 1, ( void ** )&pszPinyinString[ ucPinyinStringCnt ] );
		CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );
	}

	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

	while ( !feof( pFile ) )
	{
		int i, j;
		// Read a line:
		// KeyStroke(8 bytes):Count_of_candidate_nodes(1byte):[Candidate_count(1byte):Candidates]
		UBYTE uCandidatesNodeCount = 0;
		PINYIN_IME_SIZE_TYPE uCandidatesCharCount = 0;
		T_KeySeq oKeySeq;
		UBYTE chRet;
		PINYIN_IME_SIZE_TYPE ucInputPos = 0, ucPinyinStrPos = 0;


		memset( &oKeySeq, 0, sizeof( oKeySeq ) );

		fread( oKeySeq.m_szKeyStroke, 1, 8, pFile );

		if ( oKeySeq.m_szKeyStroke[0] == 0 )
		{
			continue;
		}

		fread( &uCandidatesNodeCount, 1, 1, pFile );

		uCandidatesNodeCount -= '0';

		for ( i = 0; i < uCandidatesNodeCount; i++ )
		{
			fread( oKeySeq.m_oCanNodes[i].m_szPinyinStr, 1, 8, pFile );

			fread( szCandidatesCharCount, 3, 1, pFile );

			if ( szCandidatesCharCount[0] == '1' && szCandidatesCharCount[1] == ' ' && szCandidatesCharCount[2] == ' ' )
			{
				uCandidatesCharCount = 0;
			}
			else
			{
				uCandidatesCharCount =  atoi( szCandidatesCharCount );

				fread( oKeySeq.m_oCanNodes[i].m_szChineseChar, 1, uCandidatesCharCount, pFile );
			}
		}

		fread( &chRet, 1, 1, pFile );

		//// Now try to search keystroke through trie teee
		//pPinyinTrie->pinyin_trie_class_methods.GetTrieNodesFromInput(
		//	oKeySeq.m_szKeyStroke,
		//	_my_strlen( oKeySeq.m_szKeyStroke ),
		//	oTrieNodes,
		//	&uRetNodes );

		for ( j = 0; j < pinyin_ime_stat_info.max_pinyin_cnt_for_each_num_str; j++ )
		{
			memset( pszPinyinString[j], 0, pinyin_ime_stat_info.max_pinyin_str_len + 1 );
		}

		ucPinyinStringCnt = 50;

        iStat = ENGAPIPinyinIMEInputNumber( oKeySeq.m_szKeyStroke,
            _my_strlen( oKeySeq.m_szKeyStroke ),
            pszPinyinString,
            &ucPinyinStringCnt );

		CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

		// Compare pinyin outputs
		// pinyin string number check:
		CU_ASSERT_EQUAL( ucPinyinStringCnt, uCandidatesNodeCount );

        // sort output first:
        _sort_pinyin_strings_ascend( pszPinyinString, ucPinyinStringCnt );

        // Pinyin string content check:
        for ( ucPinyinStrPos = 0; ucPinyinStrPos < uCandidatesNodeCount; ucPinyinStrPos++ )
        {
            CU_ASSERT_EQUAL( memcmp( pszPinyinString[ ucPinyinStrPos ],
                oKeySeq.m_oCanNodes[ucPinyinStrPos].m_szPinyinStr,
                PinyinOS_Strlen( pszPinyinString[ ucPinyinStrPos ] ) ),
                0 );

			// Check string terminator
			CU_ASSERT_EQUAL( pszPinyinString[ ucPinyinStrPos ][PinyinOS_Strlen( pszPinyinString[ ucPinyinStrPos ] )], 0 );

			memset( chinese_candidates_str, 0, pinyin_ime_stat_info.max_chinese_chars_str_len + 1 );

			// Get candidates as per current pinyin string:
			ucCandidateStringLen = 500;

            iStat = ENGAPIPinyinIMEInputPinyin( pszPinyinString[ ucPinyinStrPos ],
                PinyinOS_Strlen( pszPinyinString[ ucPinyinStrPos ] ),
                chinese_candidates_str,
                &ucCandidateStringLen );
            if ( PinyinOS_Strlen(oKeySeq.m_oCanNodes[ ucPinyinStrPos ].m_szChineseChar) != 0 )
            {
                PINYIN_IME_SIZE_TYPE ulReturnedCandidateLen = 0;

                CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

                ulReturnedCandidateLen = PinyinOS_Strlen( oKeySeq.m_oCanNodes[ ucPinyinStrPos ].m_szChineseChar );
                // Check candidate string length
                CU_ASSERT_EQUAL( ucCandidateStringLen, ulReturnedCandidateLen );

			// Check string terminator
			CU_ASSERT_EQUAL( chinese_candidates_str[PinyinOS_Strlen( chinese_candidates_str )], 0 );

                // Check candidate contents
                CU_ASSERT_EQUAL( memcmp( chinese_candidates_str,
                    oKeySeq.m_oCanNodes[ ucPinyinStrPos ].m_szChineseChar,
                    PinyinOS_Strlen( chinese_candidates_str ) ),
                    0 );
            }
            else
            {
                CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_NO_CANDIDATES );
                CU_ASSERT_EQUAL( ucCandidateStringLen, 0 );
            }

		}

		ucLastInputLen = _my_strlen( oKeySeq.m_szKeyStroke );
	}

	PinyinTrie_DestroyTrie();
	fclose( pFile );

}

void PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API_SanityCases(void)
{
	// Tests for sanity checks
	// 1. For PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEGetInformation( PINYIN_IME_STAT_INFO *pinyin_stat_info );

	PINYIN_IME_STATUS status = PINYIN_IME_STATUS_OK;

    status = ENGAPIPinyinIMEInitPinyin();

    // 1.1 pinyin_stat_info == NULL
    status = ENGAPIPinyinIMEGetInformation( NULL );

	CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

	// 2. For PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputNumber( UBYTE *number_str, PINYIN_IME_SIZE_TYPE number_str_len, PINYIN_IME_SIZE_TYPE *pinyin_str_count, UBYTE **trie_tree_node_array );
	do
	{
		const UBYTE *number_str = "23456";

		const UBYTE *pszNumberInvalid[10] =
		{
			"1234",
			"2340",
			"293#",
			"2014",
			"9302",
			"0264",
			"2640",
			"&254",
			"ang2",
			"/26-",
		};

		PINYIN_IME_SIZE_TYPE number_str_len = 5;
		PINYIN_IME_SIZE_TYPE ucPinyinCnt = 40;
		PINYIN_IME_SIZE_TYPE ucInvalidStrPos = 0;
		UBYTE szPinyinArray[10][10];

		// 2.1 number_str == NULL

        status = ENGAPIPinyinIMEInputNumber(
            NULL,
            number_str_len,
            szPinyinArray,
            &ucPinyinCnt );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

        // 2.2 number_str_len == 0
        status = ENGAPIPinyinIMEInputNumber(
            number_str,
            0,
            szPinyinArray,
            &ucPinyinCnt );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

        // 2.3 pinyin_str_count == NULL
        status = ENGAPIPinyinIMEInputNumber(
            number_str,
            0,
            szPinyinArray,
            NULL );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

		// 2.4 *pinyin_str_count < minimum needs
		PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_chinese_chars_str_len = 5;
		PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_pinyin_cnt_for_each_num_str = 10;
		ucPinyinCnt = 40;

        status = ENGAPIPinyinIMEInputNumber(
            number_str,
            5,
            szPinyinArray,
            &ucPinyinCnt );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

        // 2.5 trie_tree_node_array == NULL
        ucPinyinCnt = 140;
        status = ENGAPIPinyinIMEInputNumber(
            number_str,
            5,
            NULL,
            &ucPinyinCnt );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

        // 2.6 number_str contains invalid char(s)
        for ( ucInvalidStrPos = 0; ucInvalidStrPos < 10; ucInvalidStrPos++ )
        {
            ucPinyinCnt = 160;
            status = ENGAPIPinyinIMEInputNumber(
                pszNumberInvalid[ucInvalidStrPos],
                4,
                szPinyinArray,
                &ucPinyinCnt );

			CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
		}

	} while (0);

	// 3. for PINYIN_API PINYIN_IME_STATUS ENGAPIPinyinIMEInputPinyin( UBYTE *pinyin_str, PINYIN_IME_SIZE_TYPE pinyin_str_len, PINYIN_IME_SIZE_TYPE *chinese_candidates_str_len ,UBYTE *chinese_candidate_str );
	do
	{
		const UBYTE *pszPinyinValid = "zheng";
		const UBYTE *pszPinyinInvalid[10] =
		{
			"zhen0",
			"1quen",
			"qu1an",
			"vien/",
			"\x02zeng",
			"p\x14ing",
			"tung\x12",
			"ZHENG", // Upper case pinyin string are considered as invalid
			"Zheng",
			"zhEng",
		};
		PINYIN_IME_SIZE_TYPE ucInvalidStrPos = 0;
		PINYIN_IME_SIZE_TYPE ucCandidateStrLen = 500;
		UBYTE szCandidates[300];

        // 3.1 pinyin_str == NULL
        status = ENGAPIPinyinIMEInputPinyin(
            NULL,
            5,
            szCandidates,
            &ucCandidateStrLen );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

        // 3.2 pinyin length == 0
        status = ENGAPIPinyinIMEInputPinyin(
            pszPinyinValid,
            0,
            szCandidates,
            &ucCandidateStrLen );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

        // 3.3 ucCandidateStrLen == 0
        status = ENGAPIPinyinIMEInputPinyin(
            pszPinyinValid,
            5,
            szCandidates,
            NULL );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

		// 3.4 ucCandidateStrLen not large enough
		PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_chinese_chars_str_len = 200;
		ucCandidateStrLen = 150;

        status = ENGAPIPinyinIMEInputPinyin(
            pszPinyinValid,
            5,
            szCandidates,
            &ucCandidateStrLen );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

		// 3.5 szCandidates == NULL
		PinyinTrie_GetPinyinTrieInstance()->pinyin_trie_stat_info.max_chinese_chars_str_len = 200;
		ucCandidateStrLen = 300;

        status = ENGAPIPinyinIMEInputPinyin(
            pszPinyinValid,
            5,
            NULL,
            &ucCandidateStrLen );

		CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );

		// 3.6 invalid pinyin strings
		for ( ucInvalidStrPos = 0; ucInvalidStrPos < 10; ucInvalidStrPos++ )
		{
			ucCandidateStrLen = 300;

            status = ENGAPIPinyinIMEInputPinyin(
                pszPinyinInvalid[ ucInvalidStrPos ],
                5,
                szCandidates,
                &ucCandidateStrLen );

			CU_ASSERT_EQUAL( status, PINYIN_IME_STATUS_INVALID_ARG );
		}

	} while (0);

    ENGAPIPinyinIMEDestroyPinyin();
}


void PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API_NegativeCases(void)
{
	PINYIN_IME_STATUS iStat;
	PINYIN_IME_SIZE_TYPE ucPinyinStringCnt = 0;
	PINYIN_IME_SIZE_TYPE ucCandidateStringLen = 0;
	UBYTE *chinese_candidates_str;
	UBYTE *pszNumberKeys;
	PINYIN_IME_STAT_INFO pinyin_ime_stat_info;
	PINYIN_IME_SIZE_TYPE ucPinyinStrPos = 0;

	const UBYTE pszIllegalPinyinStrings[20][ PINYIN_MAX_INPUT_LEN ] =
	{
		"and",		// 2 trie nodes(an, d)
		"zhanq",	// 2 trie nodes(zhan,q)
		"vi",		// 2 trie nodes(v,i)
		"jiaohu",   // 2 trie nodes(jiao,hu)
		"trans",	// 4 trie nodes(t,r,an,s)

		"zzzzz",	// 5 trie nodes(z,z,z,z,z)
		"sdafe",	// 5 trie nodes(s,d,a,f,e)
		"xianren",	// 2 trie nodes(xian, ren)
		"yuen",		// 2 trie nodes(yu,en)
		"yon",		// 3 trie nodes(y,o,n)

		"dib",      // 2 trie nodes(di, b)
		"qua",      // 2 trie nodes(qu, a)
		"bpmf",		// 4 trie nodes(b,p,m,f)
		"qen",      // 2 trie nodes(q, en)
		"smart",    // 5 trie nodes(s,m,a,r,t)

		"abcdefg",  // 7 trie nodes(a,b,c,d,e,f,g)
		"lung",	    // 3 trie nodes(lu,n,g)
		"jiuz",		// 2 trie nodes(jiu,z)
		"aug",		// 3 trie nodes(a,u,g)
		"aaaaaaa",  // 7 trie nodes(a,a,a,a,a,a,a)
	};

	iStat = PinyinTrie_BuildTrie( PINYIN_UT_BLACKBOX_TEST_FILE1 );

	// Get stat info
	iStat = ENGAPIPinyinIMEGetInformation( &pinyin_ime_stat_info );
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

	// Alloc memory here
	iStat = PinyinOS_MemoryAlloc( pinyin_ime_stat_info.max_chinese_chars_str_len + 1, ( void ** )&chinese_candidates_str );
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

	iStat = PinyinOS_MemoryAlloc( pinyin_ime_stat_info.max_pinyin_str_len + 1, ( void ** )&pszNumberKeys );
	CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_OK );

	for ( ucPinyinStrPos = 0; ucPinyinStrPos < 20; ucPinyinStrPos++ )
	{
		ucCandidateStringLen = 500;

        iStat = ENGAPIPinyinIMEInputPinyin(
            pszIllegalPinyinStrings[ ucPinyinStrPos ],
            strlen( pszIllegalPinyinStrings[ ucPinyinStrPos ] ),
            chinese_candidates_str,
            &ucCandidateStringLen );

		CU_ASSERT_EQUAL( iStat, PINYIN_IME_STATUS_NO_CANDIDATES );
		CU_ASSERT_EQUAL( ucCandidateStringLen, 0 );
	}

	PinyinTrie_DestroyTrie();

}
// If possible, add some test cases that input can be cut into multiple syllables(including cases containing SEPARATOR UBYTE)

CU_TestInfo PinyinIME_TestCases_DS[] = {
    {"PinyinIME_TestCase_DS_TrieNode_SanityTests:", PinyinIME_TestCase_DS_TrieNode_SanityTests},
    {"PinyinIME_TestCase_DS_TrieNode_OperationalTests:", PinyinIME_TestCase_DS_TrieNode_OperationalTests},
    {"PinyinIME_TestCase_DS_LinkList_SanityTests:", PinyinIME_TestCase_DS_LinkList_SanityTests},
    {"PinyinIME_TestCase_DS_LinkList_OperationalTests", PinyinIME_TestCase_DS_LinkList_OperationalTests},
    CU_TEST_INFO_NULL
};

// Other test suites
CU_TestInfo PinyinIME_TestCases_Trie[] = {
    {"PinyinIME_TestCase_Trie_SanityTests:", PinyinIME_TestCase_Trie_SanityTests},
    {"PinyinIME_TestCase_Trie_WhiteBoxTests", PinyinIME_TestCase_Trie_WhiteBoxTests},
    CU_TEST_INFO_NULL
};
CU_TestInfo PinyinIME_TestCases_Blackbox[] = {
    {"PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API", PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API},
    {"PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API_SanityCases", PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API_SanityCases},
    {"PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API_NegativeCases", PinyinIME_TestCase_Trie_BlackBoxTests_SingleSyllabus_API_NegativeCases},
    CU_TEST_INFO_NULL
};

int suite_success_init(void)
{
	return 0;
}

int suite_success_clean(void)
{
	return 0;
}

CU_SuiteInfo suites[] = {
    { "Testing T9 Pinyin IME - Data structures", suite_success_init, suite_success_clean, PinyinIME_TestCases_DS },
	{ "Testing T9 Pinyin IME - Trie tree operations", suite_success_init, suite_success_clean, PinyinIME_TestCases_Trie },
	{ "Testing T9 Pinyin IME - Blackbox test cases", suite_success_init, suite_success_clean, PinyinIME_TestCases_Blackbox },
    CU_SUITE_INFO_NULL
};

void AddPinyinTestSuite()
{
    assert(NULL != CU_get_registry());
    assert(!CU_is_test_running());

    if(CUE_SUCCESS != CU_register_suites(suites)){
            fprintf(stderr, "Register suites failed - %s ", CU_get_error_msg());
            exit(EXIT_FAILURE);
    }
}

