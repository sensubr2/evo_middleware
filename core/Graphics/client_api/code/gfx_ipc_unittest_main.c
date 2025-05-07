/* Unit Test */

void gfx_ipc_client_unittest_main()
{
	test_createClientEasy();
	test_destroyClient();
    test_createGraphicscontext();
	 test_destroyGraphicscontext();
	 test_ContMemAllocate();
	 test_ContMemDeallocate();
	#if 0	
        test_ContMemAllocate();
        test_FreezeOSD();
        test_UnFreezeOSD();
        test_PopulateBlitter();
        test_Blit();
       ;
        test_ContMemDeallocate();
		test_destroyClient();
       

#endif

}
