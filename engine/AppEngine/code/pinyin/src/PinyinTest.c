

#include <stdlib.h>
#include <string.h>

#include "ChinesePinyinTestCase.h"

#include "ChinesePinyinTypes.h"
#include "ChinesePinyinTrie.h"


#include "ucos.h"

void PinyinTest()
{
	PINYIN_IME_STATUS nStatus = PINYIN_IME_STATUS_INTERNAL_ERR;
	C_PINYIN_TRIE *pPinyinTrie = PinyinTrie_GetPinyinTrieInstance();

	printf("[PINYIN] ctor() Start: ticks(%d)\n", OSTimeGet());

	nStatus = PinyinTrie_BuildTrie( PINYIN_TRIE_DATABASE_FILE );

	printf("[PINYIN] BuildTrie() = %d, End: ticks(%d)\n", nStatus, OSTimeGet() );

#ifdef EPG_PINYIN_IME_DBG
	printf("[PINYIN][MEMINFO] Total trie nodes %d\n", pPinyinTrie->pinyin_ime_mem_dbg_info.trie_tree_node_count_in_trie );
	printf("[PINYIN][MEMINFO] Total candidate nodes %d\n", pPinyinTrie->pinyin_ime_mem_dbg_info.candidate_node_count_in_trie );
	printf("[PINYIN][MEMINFO] Total memory used: %d bytes\n", pPinyinTrie->pinyin_ime_mem_dbg_info.pinyin_ime_total_memory_used );
#endif

	OSTimeDly( 100 );

	printf("[PINYIN] dtor() Start: ticks(%d)\n", OSTimeGet());

	PinyinTrie_DestroyTrie();

	printf("[PINYIN] DestroyTrie() End: ticks(%d)\n", OSTimeGet() );


}

void Pinyin_UnitTest()
{
#ifdef EPG_PINYIN_UT
	printf("[PINYIN][UT] STARTED\n");

	CU_BasicRunMode mode = CU_BRM_VERBOSE;
	if(CU_initialize_registry())
	{
		fprintf(stderr, " Initialization of Test Registry failed. ");
        exit(EXIT_FAILURE);
    }
	else
	{
		CU_basic_set_mode(mode);
#undef EPGE_DBG
#define EPGE_DBG(params)

        AddPinyinTestSuite();
        //CU_set_output_filename("Test_PinyinIME");
        //CU_list_tests_to_file();
        //CU_automated_run_tests();
		//CU_console_run_tests();
		CU_basic_run_tests();

        CU_cleanup_registry();
    }
#undef EPGE_DBG
#define EPGE_DBG(params) EPG_PINYIN_DBG(params)

	printf("[PINYIN][UT] FINISHED\n");
#endif
}

