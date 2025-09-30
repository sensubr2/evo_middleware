/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/coll.h>

#define FVarBag_HEADER_SIZE sii_reint_cast(sii_int, SII_ROUNDUP_P2(sii_sizeof(FVarBagHolder), FVarBag_STRUCT_ALIGN))


/*              */
/* FPagedMemory */
/*              */

SII_UT_TESTCASE(sii_nil) void
test_paged_memory_0001(utFTestFixture *in_fixture)
{
    FPagedMemory obj, *pm;
    void *page[10];
    sii_int i;

    if (FPagedMemory_Initialize(&obj)) {
        pm = &obj;
        for (i = 0; i < SII_ARRAYSIZE(page); i++)
            page[i] = FPagedMemory_NewPage(pm, i + 1);
        for (i = 0; i < SII_ARRAYSIZE(page); i++) {
            if (page[i])
                FPagedMemory_DeletePage(pm, page[i]);
        }
        FPagedMemory_Finalize(pm);
    }

    if (FPagedMemory_Initialize(&obj)) {
        pm = &obj;
        for (i = 0; i < SII_ARRAYSIZE(page); i++)
            page[i] = FPagedMemory_NewPage(pm, i + 1);
        FPagedMemory_Finalize(pm); /* Instead of deleting page individually */
    }
}


/*         */
/* FVarBag */
/*         */

#ifdef SII_CONFIG_DEBUG

static void
test_varbag_iterator(FVarBag *in_varbag, FVarBagIter *inout_iter)
{
    FVarBagPage *page;
    FVarBagHolder *holder;
    sii_int size;

    while (FVarBag_IterValid(in_varbag, inout_iter)) {
        switch (FVarBag_IterPeekType(in_varbag, inout_iter)) {
        case FVarBagIter_TYPE_PAGE:
            size = FVarBag_IterPeekSize(in_varbag, inout_iter);
            page = FVarBag_IterPeekPage(in_varbag, inout_iter);
            SII_DP(("- PAGE (%d)", size));
            SII_UT_ASSERT(FPagedMemory_PageTail(&in_varbag->fPagedMemory, &page->fBase) == SII_PTR_BYTEINCR(page, size));
            break;
        case FVarBagIter_TYPE_FREE_HOLDER:
            size = FVarBag_IterPeekSize(in_varbag, inout_iter);
            holder = FVarBag_IterPeekHolder(in_varbag, inout_iter);
            SII_DP(("--- FREE HOLDER (%d)", size));
            SII_UT_ASSERT(FVarBag_GetHolderSize(in_varbag, holder) == size);
            break;
        case FVarBagIter_TYPE_USED_HOLDER:
            size = FVarBag_IterPeekSize(in_varbag, inout_iter);
            holder = FVarBag_IterPeekHolder(in_varbag, inout_iter);
            SII_DP(("--- USED HOLDER (%d)", size));
            SII_UT_ASSERT(FVarBag_GetHolderSize(in_varbag, holder) == size);
            break;
        default:
            SII_ASSERT(sii_false);
            break;
        }
        FVarBag_IterNext(in_varbag, inout_iter);
    }
}

static void
test_varbag_alloc_failure_proc(FVarBag *self, sii_opaque in_userdata)
{
    sii_int data;

    data = sii_reint_cast(sii_int, in_userdata);
    SII_UT_ASSERT(data == -2 || data == -3);
    if (data == -2) {
        FVarBag_SetAllocFailure(self, 3, test_varbag_alloc_failure_proc, sii_reint_cast(sii_opaque, -3));
    }
}

#endif

SII_UT_TESTCASE(sii_nil) void
test_varbag_0001(utFTestFixture *in_fixture)
{
    FVarBag o_varbag, *varbag;
    void *p[25];
    sii_int i;

    varbag = &o_varbag;
    SII_VERIFY(FVarBag_Initialize(varbag));

    p[0] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[1] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 0);
    p[2] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[3] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 0);
    p[4] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[5] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 256);
    p[6] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[7] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 512);
    p[8] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[9] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_SHORT_MAX);
    p[10] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[11] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_HALF_MAX);
    p[12] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[13] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_SHORT_MAX - FVarBag_HEADER_SIZE);
    p[14] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[15] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_HALF_MAX - FVarBag_HEADER_SIZE);
    p[16] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[17] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_SHORT_MAX - FVarBag_HEADER_SIZE - FVarBag_PAGE_HEADER_SIZE);
    p[18] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[19] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_HALF_MAX - FVarBag_HEADER_SIZE - FVarBag_PAGE_HEADER_SIZE);
    p[20] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[21] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_SHORT_MAX - FVarBag_HEADER_SIZE - FVarBag_PAGE_HEADER_SIZE - FVarBag_STRUCT_ALIGN);
    p[22] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);
    p[23] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, SII_HALF_MAX - FVarBag_HEADER_SIZE - FVarBag_PAGE_HEADER_SIZE - FVarBag_STRUCT_ALIGN);
    p[24] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 7);

#ifdef SII_CONFIG_DEBUG
    {
        FVarBagIter iter;

        SII_DP(("Dump All"));
        FVarBag_IterHead(varbag, &iter);
        test_varbag_iterator(varbag, &iter);
        SII_DP(("Dump in page"));
        FVarBag_IterHeadInPage(varbag, sii_reint_cast(FVarBagHolder *, p[0]), &iter);
        test_varbag_iterator(varbag, &iter);
    }
#endif

    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        FVarBag_FreeHolder(varbag, p[i]);
    }
    FVarBag_Finalize(varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_varbag_0002(utFTestFixture *in_fixture)
{
#ifdef SII_CONFIG_DEBUG
    FVarBag o_varbag, *varbag;
    void *p[10];
    sii_int i;

    varbag = &o_varbag;
    SII_VERIFY(FVarBag_Initialize(varbag));

    FVarBag_SetAllocFailure(varbag, 2, test_varbag_alloc_failure_proc, sii_reint_cast(sii_opaque, -2));
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        p[i] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, 2);
        if (i == 1 || i == 4) {
            SII_UT_ASSERT(!p[i]);
        } else {
            SII_UT_ASSERT(p[i]);
        }
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        if (p[i]) {
            FVarBag_FreeHolder(varbag, p[i]);
        }
    }

    FVarBag_Finalize(varbag);
#endif
}

SII_UT_TESTCASE(sii_nil) void
test_varbag_0003(utFTestFixture *in_fixture)
{
    FVarBag o_varbag, *varbag;
    FBag o_bag, *bag;
    FList o_list, *list;
    FTree o_tree, *tree;
    int *p[1000];
    sii_int i;

    SII_VERIFY(FVarBag_Initialize(&o_varbag));
    varbag = &o_varbag;
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        p[i] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, i * 7);
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=3) {
        FVarBag_FreeHolder(varbag, p[i]);
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=3) {
        p[i] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE,  i * 9);
    }
    FVarBag_FreeHolder(varbag, p[11]);
    FVarBag_FreeHolder(varbag, p[13]);
    p[11] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE,  SII_SHORT_MAX);
    p[13] = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE,  SII_HALF_MAX);
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        FVarBag_FreeHolder(varbag, p[i]);
    }
    FVarBag_Finalize(varbag);

    SII_VERIFY(FVarBag_Initialize(&o_varbag));
    varbag = &o_varbag;
    SII_VERIFY(FBag_Initialize(&o_bag, varbag));
    bag = &o_bag;
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        p[i] = FBag_NewItem(bag, i * 11 + sii_sizeof(sii_int));
        *p[i] = i;
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=5) {
        SII_UT_ASSERT(*p[i] == i);
        FBag_DeleteItem(bag, p[i]);
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=5) {
        p[i] = FBag_NewItem(bag, i * 13 + sii_sizeof(sii_int));
        *p[i] = i;
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        SII_UT_ASSERT(*p[i] == i);
        FBag_DeleteItem(bag, p[i]);
    }
    FBag_Finalize(bag);
    FVarBag_Finalize(varbag);


    SII_VERIFY(FVarBag_Initialize(&o_varbag));
    varbag = &o_varbag;
    SII_VERIFY(FList_Initialize(&o_list, varbag));
    list = &o_list;
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        p[i] = FList_NewItem(list, i * 17 + sii_sizeof(sii_int));
        *p[i] = i;
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=7) {
        SII_UT_ASSERT(*p[i] == i);
        FList_DeleteItem(list, p[i]);
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=7) {
        p[i] = FList_NewItem(list, i * 19 + sii_sizeof(sii_int));
        *p[i] = i;
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        SII_UT_ASSERT(*p[i] == i);
        FList_DeleteItem(list, p[i]);
    }
    FList_Finalize(list);
    FVarBag_Finalize(varbag);


    SII_VERIFY(FVarBag_Initialize(&o_varbag));
    varbag = &o_varbag;
    SII_VERIFY(FTree_Initialize(&o_tree, varbag));
    tree = &o_tree;
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        p[i] = FTree_NewItem(tree, i * 7 + sii_sizeof(sii_int));
        *p[i] = i;
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=3) {
        SII_UT_ASSERT(*p[i] == i);
        FTree_DeleteItem(tree, p[i]);
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i+=3) {
        p[i] = FTree_NewItem(tree, i * 9 + sii_sizeof(sii_int));
        *p[i] = i;
    }
    for (i = 0; i < SII_ARRAYSIZE(p); i++) {
        SII_UT_ASSERT(*p[i] == i);
        FTree_DeleteItem(tree, p[i]);
    }
    FTree_Finalize(tree);
    FVarBag_Finalize(varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_varbag_0004(utFTestFixture *in_fixture)
{
    FVarBag o_varbag, *varbag;
    FBag o_bag, *bag;
    FList o_list, *list;
    FTree o_tree, *tree;
    void *p;
    sii_int alloc_size, holder_size, item_size;

    varbag = &o_varbag;
    SII_VERIFY(FVarBag_Initialize(varbag));
    bag = &o_bag;
    SII_VERIFY(FBag_Initialize(bag, varbag));
    list = &o_list;
    SII_VERIFY(FList_Initialize(list, varbag));
    tree = &o_tree;
    SII_VERIFY(FTree_Initialize(tree, varbag));

    alloc_size = sii_sizeof(sii_int);
    p = FVarBag_AllocHolder(varbag, FVarBag_HEADER_SIZE, alloc_size);
    *sii_reint_cast(sii_int *, SII_PTR_BYTEINCR(p, FVarBag_HEADER_SIZE)) = 0x1234;
    holder_size = FVarBag_GetHolderSize(varbag, p);
    SII_DP(("FVarBag %d --> %d", alloc_size, holder_size));
    alloc_size = 4096;
    p = FVarBag_ReallocHolder(varbag, p, FVarBag_HEADER_SIZE, sii_sizeof(sii_int), alloc_size);
    holder_size = FVarBag_GetHolderSize(varbag, p);
    SII_DP(("FVarBag %d --> %d", alloc_size, holder_size));
    alloc_size = 0x10000;
    p = FVarBag_ReallocHolder(varbag, p, FVarBag_HEADER_SIZE, sii_sizeof(sii_int), alloc_size);
    holder_size = FVarBag_GetHolderSize(varbag, p);
    SII_DP(("FVarBag %d --> %d", alloc_size, holder_size));
    alloc_size = 0x40000;
    p = FVarBag_ReallocHolder(varbag, p, FVarBag_HEADER_SIZE, sii_sizeof(sii_int), alloc_size);
    holder_size = FVarBag_GetHolderSize(varbag, p);
    SII_DP(("FVarBag %d --> %d", alloc_size, holder_size));
    SII_UT_ASSERT(*sii_reint_cast(sii_int *, SII_PTR_BYTEINCR(p, FVarBag_HEADER_SIZE)) == 0x1234);
    FVarBag_FreeHolder(varbag, p);

    alloc_size = sii_sizeof(sii_int);
    p = FBag_NewItem(bag, alloc_size);
    *sii_reint_cast(sii_int *, p) = 0x1234;
    holder_size = FBag_GetItemHolderSize(bag, p);
    item_size = FBag_GetItemSize(bag, p);
    SII_DP(("FBag %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 4096;
    p = FBag_ResizeItem(bag, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FBag_GetItemHolderSize(bag, p);
    item_size = FBag_GetItemSize(bag, p);
    SII_DP(("FBag %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 0x10000;
    p = FBag_ResizeItem(bag, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FBag_GetItemHolderSize(bag, p);
    item_size = FBag_GetItemSize(bag, p);
    SII_DP(("FBag %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 0x40000;
    p = FBag_ResizeItem(bag, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FBag_GetItemHolderSize(bag, p);
    item_size = FBag_GetItemSize(bag, p);
    SII_DP(("FBag %d --> %d , %d", alloc_size, holder_size, item_size));
    SII_UT_ASSERT(*sii_reint_cast(sii_int *, p) == 0x1234);
    FBag_DeleteItem(bag, p);

    alloc_size = sii_sizeof(sii_int);
    p = FList_NewItem(list, alloc_size);
    *sii_reint_cast(sii_int *, p) = 0x1234;
    holder_size = FList_GetItemHolderSize(list, p);
    item_size = FList_GetItemSize(list, p);
    SII_DP(("FList %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 4096;
    p = FList_ResizeItem(list, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FList_GetItemHolderSize(list, p);
    item_size = FList_GetItemSize(list, p);
    SII_DP(("FList %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 0x10000;
    p = FList_ResizeItem(list, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FList_GetItemHolderSize(list, p);
    item_size = FList_GetItemSize(list, p);
    SII_DP(("FList %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 0x40000;
    p = FList_ResizeItem(list, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FList_GetItemHolderSize(list, p);
    item_size = FList_GetItemSize(list, p);
    SII_DP(("FList %d --> %d , %d", alloc_size, holder_size, item_size));
    SII_UT_ASSERT(*sii_reint_cast(sii_int *, p) == 0x1234);
    FList_DeleteItem(list, p);

    alloc_size = sii_sizeof(sii_int);
    p = FTree_NewItem(tree, alloc_size);
    *sii_reint_cast(sii_int *, p) = 0x1234;
    holder_size = FTree_GetItemHolderSize(tree, p);
    item_size = FTree_GetItemSize(tree, p);
    SII_DP(("FTree %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 4096;
    p = FTree_ResizeItem(tree, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FTree_GetItemHolderSize(tree, p);
    item_size = FTree_GetItemSize(tree, p);
    SII_DP(("FTree %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 0x10000;
    p = FTree_ResizeItem(tree, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FTree_GetItemHolderSize(tree, p);
    item_size = FTree_GetItemSize(tree, p);
    SII_DP(("FTree %d --> %d , %d", alloc_size, holder_size, item_size));
    alloc_size = 0x40000;
    p = FTree_ResizeItem(tree, p, sii_sizeof(sii_int), alloc_size);
    holder_size = FTree_GetItemHolderSize(tree, p);
    item_size = FTree_GetItemSize(tree, p);
    SII_DP(("FTree %d --> %d , %d", alloc_size, holder_size, item_size));
    SII_UT_ASSERT(*sii_reint_cast(sii_int *, p) == 0x1234);
    FTree_DeleteItem(tree, p);

    FTree_Finalize(tree);
    FList_Finalize(list);
    FBag_Finalize(bag);
    FVarBag_Finalize(varbag);
}


/*      */
/* FBag */
/*      */

SII_UT_TESTCASE(sii_nil) void
test_bag_0001(utFTestFixture *in_fixture)
{
    FVarBag o_varbag, *varbag;
    FBag o_bag, *bag;
    sii_word *item0, *item1;

    varbag = &o_varbag;
    SII_VERIFY(FVarBag_Initialize(varbag));
    bag = &o_bag;
    SII_VERIFY(FBag_Initialize(bag, varbag));

    item0 = FBag_NewItem(bag, 2 * sii_sizeof(sii_int)); SII_ASSERT(item0);
    FBag_SetItemUserData(bag, item0, sii_reint_cast(sii_opaque, 0x55aa33cc));
    item0[0] = 0x01234567; item0[1] = 0x89abcdef;

    item1 = FBag_ResizeItem(bag, item0, 2 * sii_sizeof(sii_int), 4 * sii_sizeof(sii_int)); SII_ASSERT(item1);
    SII_UT_ASSERT(FBag_GetItemUserData(bag, item1) == sii_reint_cast(sii_opaque, 0x55aa33cc));
    SII_UT_ASSERT(item1[0] == 0x01234567 && item1[1] == 0x89abcdef);
    item1[2] = 0xfedcba98; item1[3] = 0x76543210;

    item0 = FBag_ResizeItem(bag, item1, 4 * sii_sizeof(sii_int), 2 * sii_sizeof(sii_int)); SII_ASSERT(item0);
    SII_UT_ASSERT(FBag_GetItemUserData(bag, item0) == sii_reint_cast(sii_opaque, 0x55aa33cc));
    SII_UT_ASSERT(item0[0] == 0x01234567 && item0[1] == 0x89abcdef);

    FBag_DeleteItem(bag, item0);

    item0 = FBag_ResizeItem(bag, sii_nil, 0, 2 * sii_sizeof(sii_int)); SII_ASSERT(item0);
    FBag_SetItemUserData(bag, item0, sii_reint_cast(sii_opaque, 0x55aa33cc));
    item0[0] = 0x01234567; item0[1] = 0x89abcdef;

    item1 = FBag_ResizeItem(bag, item0, 2 * sii_sizeof(sii_int), 4 * sii_sizeof(sii_int)); SII_ASSERT(item1);
    SII_UT_ASSERT(FBag_GetItemUserData(bag, item1) == sii_reint_cast(sii_opaque, 0x55aa33cc));
    SII_UT_ASSERT(item1[0] == 0x01234567 && item1[1] == 0x89abcdef);
    item1[2] = 0xfedcba98; item1[3] = 0x76543210;

    item0 = FBag_ResizeItem(bag, item1, 4 * sii_sizeof(sii_int), 2 * sii_sizeof(sii_int)); SII_ASSERT(item0);
    SII_UT_ASSERT(FBag_GetItemUserData(bag, item0) == sii_reint_cast(sii_opaque, 0x55aa33cc));
    SII_UT_ASSERT(item0[0] == 0x01234567 && item0[1] == 0x89abcdef);

    FBag_DeleteItem(bag, item0);

    FBag_Finalize(bag);
    FVarBag_Finalize(varbag);
}


/*       */
/* FList */
/*       */

SII_UT_TESTCASE(sii_nil) void
test_list_0001(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FList obj, *list;
    sii_int *item[10];
    sii_int *p, i;
    sii_bool ok;

    ok = FVarBag_Initialize(&varbag); SII_ASSERT(ok);
    ok = FList_Initialize(&obj, &varbag); SII_ASSERT(ok);
    list = &obj;
    for (i = 0; i < SII_ARRAYSIZE(item); i++) {
        item[i] = FList_NewItem(list, sii_sizeof(sii_int));
        *item[i] = i;
        FList_Append(list, item[i]);
    }
    p = FList_First(list);
    while (p) {
        SII_DPW(("%d ", *p));
        p = FList_Next(list, p);
    }
    SII_DP((""));
    FList_Unchain(list, item[4]);
    p = FList_First(list);
    while (p) {
        SII_DPW(("%d ", *p));
        p = FList_Next(list, p);
    }
    SII_DP((""));
    p = FList_First(list);
    while (p) {
        FList_Unchain(list, p);
        FList_DeleteItem(list, p);
        p = FList_First(list);
    }
    FList_DeleteItem(list, item[4]);
    FList_Finalize(list);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_list_0002(utFTestFixture *in_fixture)
{
    FVarBag o_varbag, *varbag;
    FList o_list, *list;
    sii_int *item[3], i, *p;

    varbag = &o_varbag;
    SII_VERIFY(FVarBag_Initialize(varbag));
    list = &o_list;
    SII_VERIFY(FList_Initialize(list, varbag));

    item[0] = FList_NewItem(list, sii_sizeof(sii_int) * 7); SII_ASSERT(item[0]);
    *item[0] = 0; FList_SetItemUserData(list, item[0], sii_reint_cast(sii_opaque, 3));
    item[1] = FList_NewItem(list, sii_sizeof(sii_int) * 5); SII_ASSERT(item[1]);
    *item[1] = 1; FList_SetItemUserData(list, item[1], sii_reint_cast(sii_opaque, 5));
    item[2] = FList_NewItem(list, sii_sizeof(sii_int) * 3); SII_ASSERT(item[2]);
    *item[2] = 2; FList_SetItemUserData(list, item[2], sii_reint_cast(sii_opaque, 7));

    FList_Append(list, item[0]); SII_UT_ASSERT(sii_reint_cast(sii_int, FList_GetItemUserData(list, item[0])) == 3);
    FList_Append(list, item[1]); SII_UT_ASSERT(sii_reint_cast(sii_int, FList_GetItemUserData(list, item[1])) == 5);
    FList_Append(list, item[2]); SII_UT_ASSERT(sii_reint_cast(sii_int, FList_GetItemUserData(list, item[2])) == 7);

    item[0] = FList_ResizeItem(list, item[0], sii_sizeof(sii_int) * 7, sii_sizeof(sii_int) * 3); SII_ASSERT(item[0]);
    item[1] = FList_ResizeItem(list, item[1], sii_sizeof(sii_int) * 5, sii_sizeof(sii_int) * 5); SII_ASSERT(item[1]);
    item[2] = FList_ResizeItem(list, item[2], sii_sizeof(sii_int) * 3, sii_sizeof(sii_int) * 7); SII_ASSERT(item[2]);

    p = FList_First(list);
    SII_UT_ASSERT(*p == 0 && sii_reint_cast(sii_int, FList_GetItemUserData(list, p)) == 3);
    p = FList_Next(list, p);
    SII_UT_ASSERT(*p == 1 && sii_reint_cast(sii_int, FList_GetItemUserData(list, p)) == 5);
    p = FList_Next(list, p);
    SII_UT_ASSERT(*p == 2 && sii_reint_cast(sii_int, FList_GetItemUserData(list, p)) == 7);
    p = FList_Next(list, p);
    SII_UT_ASSERT(!p);

    for (i = 0; i < SII_ARRAYSIZE(item); i++) {
        FList_DeleteItem(list, item[i]);
    }

    FList_Finalize(list);
    FVarBag_Finalize(varbag);
}


/*       */
/* FTree */
/*       */

struct FTreeTravTest_ {
    FTree *fTree;
    sii_int fLevel;
    FTreeTraverse fTrav;
};
typedef struct FTreeTravTest_ FTreeTravTest;

static void
test_tree_dump(FTree *in_tree, sii_int *in_item, sii_int in_lvl)
{
    sii_int *item, *child;
    sii_int i;

    item = in_item;
    for (;;){
        for (i = 0; i < in_lvl; i++){
            SII_DPW(("--"));
        }
        SII_DP(("%d", *item));

        child = (sii_int *)FTree_FirstChild(in_tree, item);
        if (child){
            test_tree_dump(in_tree, child, in_lvl + 1);
        }

        item = FTree_Next(in_tree, item);
        if (!item){
            break;
        }
    }
}

static void
test_tree_dump2(FTree *in_tree, sii_int *in_item, sii_int in_lvl)
{
    FTreeTraverse trav;
    sii_int dir, depth, i, lvl;
    sii_int *item;

    lvl = in_lvl;
    FTreeTraverse_Initialize(&trav, in_item, SII_DOWN);
    for (;;){
        if (FTreeTraverse_Visited(&trav, in_item, SII_UP))
            break;
        depth = FTreeTraverse_Next(&trav, in_tree, sii_reint_cast(void **, &item), &dir);
        lvl += depth;
        if (dir == SII_DOWN){
            for (i = 0; i < lvl; i++){
                SII_DPW(("--"));
            }
            SII_DP(("%d", *item));
        }
    }
}

static sii_bool
test_tree_traverse_init(FTreeTravTest *self, FTree *in_tree)
{
    self->fTree = in_tree;
    self->fLevel = 0;
    FTreeTraverse_Initialize(&self->fTrav, FTree_Root(in_tree), SII_DOWN);
    return sii_true;
}

static sii_bool
test_tree_traverse_next(FTreeTravTest *self, sii_int in_lvl, sii_int in_val)
{
    sii_int *item;
    sii_int depth, dir;
    sii_bool result;

    for (;;){
        depth = FTreeTraverse_Next(&self->fTrav, self->fTree, sii_reint_cast(void **, &item), &dir);
        self->fLevel += depth;
        if (dir == SII_DOWN)
            break;
    }
    result = (*item == in_val) && (self->fLevel == in_lvl);
    if (!result)
        SII_DP(("val = %d, lvl = %d", *item, self->fLevel));
    return result;
}

SII_UT_TESTCASE(sii_nil) void
test_tree_0001(utFTestFixture *in_fixture)
{
    FTreeTravTest trav;
    FVarBag varbag;
    FTree obj, *tree;
    sii_int *itemp[7], i;
    sii_bool ok;

    ok = FVarBag_Initialize(&varbag);
    SII_ASSERT(ok);
    ok = FTree_Initialize(&obj, &varbag);
    SII_ASSERT(ok);
    tree = &obj;

    itemp[0] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[0] != sii_nil); *itemp[0] = 0;
    itemp[1] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[1] != sii_nil); *itemp[1] = 1;
    itemp[2] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[2] != sii_nil); *itemp[2] = 2;
    itemp[3] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[3] != sii_nil); *itemp[3] = 3;
    itemp[4] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[4] != sii_nil); *itemp[4] = 4;
    itemp[5] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[5] != sii_nil); *itemp[5] = 5;
    itemp[6] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[6] != sii_nil); *itemp[6] = 6;

    /*
      0
      --1
      ----3
      ----4
      --2
      ----5
      ----6
    */
    FTree_SetRoot(tree, itemp[0]);
    FTree_ChainChildAfter(tree, itemp[0], sii_nil, itemp[1]);
    FTree_ChainChildAfter(tree, itemp[1], sii_nil, itemp[3]);
    FTree_ChainChildAfter(tree, itemp[1], itemp[3], itemp[4]);
    FTree_ChainChildAfter(tree, itemp[0], itemp[1], itemp[2]);
    FTree_ChainChildAfter(tree, itemp[2], sii_nil, itemp[5]);
    FTree_ChainChildBefore(tree, itemp[2], sii_nil, itemp[6]);

    test_tree_dump(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 5));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 6));

    for (i = 0; i < SII_ARRAYSIZE(itemp); i++) {
        FTree_Unchain(tree, itemp[i]);
        FTree_DeleteItem(tree, itemp[i]);
    }

    FTree_Finalize(tree);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_tree_0002(utFTestFixture *in_fixture)
{
    FTreeTravTest trav;
    FVarBag varbag;
    FTree obj, *tree;
    sii_int *itemp[7], i;
    sii_bool ok;

    ok = FVarBag_Initialize(&varbag);
    SII_ASSERT(ok);
    ok = FTree_Initialize(&obj, &varbag);
    SII_ASSERT(ok);
    tree = &obj;

    itemp[0] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[0] != sii_nil); *itemp[0] = 0;
    itemp[1] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[1] != sii_nil); *itemp[1] = 1;
    itemp[2] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[2] != sii_nil); *itemp[2] = 2;
    itemp[3] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[3] != sii_nil); *itemp[3] = 3;
    itemp[4] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[4] != sii_nil); *itemp[4] = 4;
    itemp[5] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[5] != sii_nil); *itemp[5] = 5;
    itemp[6] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[6] != sii_nil); *itemp[6] = 6;

    /*
      0
      --1
      ----3
      ----4
      --2
      ----5
      ----6
    */
    FTree_SetRoot(tree, itemp[0]);
    FTree_ChainChildFirst(tree, itemp[0], itemp[1]);
    FTree_ChainChildFirst(tree, itemp[1], itemp[3]);
    FTree_ChainChildLast(tree, itemp[1], itemp[4]);
    FTree_ChainChildLast(tree, itemp[0], itemp[2]);
    FTree_ChainChildLast(tree, itemp[2], itemp[5]);
    FTree_ChainChildLast(tree, itemp[2], itemp[6]);

    test_tree_dump2(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 5));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 6));

    for (i = 0; i < SII_ARRAYSIZE(itemp); i++) {
        FTree_Unchain(tree, itemp[i]);
        FTree_DeleteItem(tree, itemp[i]);
    }

    FTree_Finalize(tree);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_tree_0003(utFTestFixture *in_fixture)
{
    FTreeTravTest trav;
    FVarBag varbag;
    FTree obj, *tree;
    sii_int *itemp[7], i;
    sii_bool ok;

    ok = FVarBag_Initialize(&varbag);
    SII_ASSERT(ok);
    ok = FTree_Initialize(&obj, &varbag);
    SII_ASSERT(ok);
    tree = &obj;

    itemp[0] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[0] != sii_nil); *itemp[0] = 0;
    itemp[1] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[1] != sii_nil); *itemp[1] = 1;
    itemp[2] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[2] != sii_nil); *itemp[2] = 2;
    itemp[3] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[3] != sii_nil); *itemp[3] = 3;
    itemp[4] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[4] != sii_nil); *itemp[4] = 4;
    itemp[5] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[5] != sii_nil); *itemp[5] = 5;
    itemp[6] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[6] != sii_nil); *itemp[6] = 6;

    /*
      0
      --1
      ----2
      ------3
      --------4
      ----------5
      ------------6
    */
    FTree_SetRoot(tree, itemp[0]);
    FTree_ChainChildLast(tree, itemp[0], itemp[1]);
    FTree_ChainChildLast(tree, itemp[1], itemp[2]);
    FTree_ChainChildLast(tree, itemp[2], itemp[3]);
    FTree_ChainChildLast(tree, itemp[3], itemp[4]);
    FTree_ChainChildLast(tree, itemp[4], itemp[5]);
    FTree_ChainChildLast(tree, itemp[5], itemp[6]);

    test_tree_dump2(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 3, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 4, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 5, 5));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 6, 6));

    for (i = 0; i < SII_ARRAYSIZE(itemp); i++) {
        FTree_Unchain(tree, itemp[i]);
        FTree_DeleteItem(tree, itemp[i]);
    }

    FTree_Finalize(tree);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_tree_0004(utFTestFixture *in_fixture)
{
    FTreeTravTest trav;
    FVarBag varbag;
    FTree obj, *tree;
    sii_int *itemp[7], i;
    sii_bool ok;

    ok = FVarBag_Initialize(&varbag);
    SII_ASSERT(ok);
    ok = FTree_Initialize(&obj, &varbag);
    SII_ASSERT(ok);
    tree = &obj;

    itemp[0] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[0] != sii_nil); *itemp[0] = 0;
    itemp[1] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[1] != sii_nil); *itemp[1] = 1;
    itemp[2] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[2] != sii_nil); *itemp[2] = 2;
    itemp[3] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[3] != sii_nil); *itemp[3] = 3;
    itemp[4] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[4] != sii_nil); *itemp[4] = 4;
    itemp[5] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[5] != sii_nil); *itemp[5] = 5;
    itemp[6] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[6] != sii_nil); *itemp[6] = 6;

    /*
      0
      --1
      --2
      ----3
      ----4
      --5
      --6
    */
    FTree_SetRoot(tree, itemp[0]);
    FTree_ChainChildLast(tree, itemp[0], itemp[1]);
    FTree_ChainChildLast(tree, itemp[0], itemp[2]);
    FTree_ChainChildLast(tree, itemp[2], itemp[3]);
    FTree_ChainChildLast(tree, itemp[2], itemp[4]);
    FTree_ChainChildLast(tree, itemp[0], itemp[5]);
    FTree_ChainChildLast(tree, itemp[0], itemp[6]);

    test_tree_dump2(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 5));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 6));

    /*
      0
      --1
      --2
      ----3
      ----4
      --6
    */
    FTree_Unchain(tree, itemp[5]);
    test_tree_dump2(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 6));

    /*
      0
      --1
      --2
      ----3
      ----4
      ------5
      --6
    */
    FTree_ChainChildLast(tree, itemp[4], itemp[5]);
    test_tree_dump2(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 3, 5));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 6));

    /*
      0
      --1
      --6
      ----2
      ------3
      ------4
      --------5
    */
    FTree_Unchain(tree, itemp[2]);
    FTree_ChainChildLast(tree, itemp[6], itemp[2]);
    test_tree_dump2(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 6));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 3, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 3, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 4, 5));

    for (i = 0; i < SII_ARRAYSIZE(itemp); i++) {
        FTree_Unchain(tree, itemp[i]);
        FTree_DeleteItem(tree, itemp[i]);
    }

    FTree_Finalize(tree);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_tree_0005(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FTree obj, *tree;
    void *item1, *item2;
    sii_bool ok;

    ok = FVarBag_Initialize(&varbag);
    SII_ASSERT(ok);
    ok = FTree_Initialize(&obj, &varbag);
    SII_ASSERT(ok);
    tree = &obj;

    item1 = FTree_NewItem(tree, 1); SII_ASSERT(item1 != sii_nil);
    item2 = FTree_NewItem(tree, 1); SII_ASSERT(item2 != sii_nil);
    SII_UT_ASSERT(FTree_Next(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Prev(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Parent(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_FirstChild(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_LastChild(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Next(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_Prev(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_Parent(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_FirstChild(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_LastChild(tree, item2) == sii_nil);
    FTree_ChainChildLast(tree, item1, item2);
    SII_UT_ASSERT(FTree_Next(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Prev(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Parent(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_FirstChild(tree, item1) == item2);
    SII_UT_ASSERT(FTree_LastChild(tree, item1) == item2);
    SII_UT_ASSERT(FTree_Next(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_Prev(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_Parent(tree, item2) == item1);
    SII_UT_ASSERT(FTree_FirstChild(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_LastChild(tree, item2) == sii_nil);
    FTree_Unchain(tree, item2);
    SII_UT_ASSERT(FTree_Next(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Prev(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Parent(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_FirstChild(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_LastChild(tree, item1) == sii_nil);
    SII_UT_ASSERT(FTree_Next(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_Prev(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_Parent(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_FirstChild(tree, item2) == sii_nil);
    SII_UT_ASSERT(FTree_LastChild(tree, item2) == sii_nil);

    FTree_DeleteItem(tree, item1);
    FTree_DeleteItem(tree, item2);

    FTree_Finalize(tree);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_tree_0006(utFTestFixture *in_fixture)
{
    FTreeTravTest trav;
    FVarBag varbag;
    FTree obj, *tree;
    sii_int *itemp[7], i;
    sii_bool ok;

    ok = FVarBag_Initialize(&varbag);
    SII_ASSERT(ok);
    ok = FTree_Initialize(&obj, &varbag);
    SII_ASSERT(ok);
    tree = &obj;

    itemp[0] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[0] != sii_nil); *itemp[0] = 0;
    itemp[1] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[1] != sii_nil); *itemp[1] = 1;
    itemp[2] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[2] != sii_nil); *itemp[2] = 2;
    itemp[3] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[3] != sii_nil); *itemp[3] = 3;
    itemp[4] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[4] != sii_nil); *itemp[4] = 4;
    itemp[5] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[5] != sii_nil); *itemp[5] = 5;
    itemp[6] = (sii_int *)FTree_NewItem(tree, sii_sizeof(sii_int)); SII_ASSERT(itemp[6] != sii_nil); *itemp[6] = 6;

    /*
      0
      --4
      --5
      --6
      --1
      --2
      --3
    */
    FTree_SetRoot(tree, itemp[0]);
    FTree_ChainChildBefore(tree, itemp[0], sii_nil, itemp[1]);
    FTree_ChainChildBefore(tree, itemp[0], sii_nil, itemp[2]);
    FTree_ChainChildBefore(tree, itemp[0], sii_nil, itemp[3]);
    FTree_ChainChildBefore(tree, itemp[0], itemp[1], itemp[4]);
    FTree_ChainChildBefore(tree, itemp[0], itemp[1], itemp[5]);
    FTree_ChainChildBefore(tree, itemp[0], itemp[1], itemp[6]);

    test_tree_dump(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 5));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 6));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 3));

    for (i = 0; i < SII_ARRAYSIZE(itemp); i++) {
        FTree_Unchain(tree, itemp[i]);
        FTree_DeleteItem(tree, itemp[i]);
    }

    FTree_Finalize(tree);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_tree_0007(utFTestFixture *in_fixture)
{
    FTreeTravTest trav;
    FVarBag o_varbag, *varbag;
    FTree o_tree, *tree;
    sii_int *item[7], i;

    varbag = &o_varbag;
    SII_VERIFY(FVarBag_Initialize(varbag));
    tree = &o_tree;
    SII_VERIFY(FTree_Initialize(tree, varbag));

    item[0] = FTree_NewItem(tree, sii_sizeof(sii_int) * 19); SII_ASSERT(item[0]);
    *item[0] = 0; FTree_SetItemUserData(tree, item[0], sii_reint_cast(sii_opaque, 3));
    item[1] = FTree_NewItem(tree, sii_sizeof(sii_int) * 17); SII_ASSERT(item[1]);
    *item[1] = 1; FTree_SetItemUserData(tree, item[1], sii_reint_cast(sii_opaque, 5));
    item[2] = FTree_NewItem(tree, sii_sizeof(sii_int) * 13); SII_ASSERT(item[2]);
    *item[2] = 2; FTree_SetItemUserData(tree, item[2], sii_reint_cast(sii_opaque, 7));
    item[3] = FTree_NewItem(tree, sii_sizeof(sii_int) * 11); SII_ASSERT(item[3]);
    *item[3] = 3; FTree_SetItemUserData(tree, item[3], sii_reint_cast(sii_opaque, 11));
    item[4] = FTree_NewItem(tree, sii_sizeof(sii_int) * 7); SII_ASSERT(item[4]);
    *item[4] = 4; FTree_SetItemUserData(tree, item[4], sii_reint_cast(sii_opaque, 13));
    item[5] = FTree_NewItem(tree, sii_sizeof(sii_int) * 5); SII_ASSERT(item[5]);
    *item[5] = 5; FTree_SetItemUserData(tree, item[5], sii_reint_cast(sii_opaque, 17));
    item[6] = FTree_NewItem(tree, sii_sizeof(sii_int) * 3); SII_ASSERT(item[6]);
    *item[6] = 6; FTree_SetItemUserData(tree, item[6], sii_reint_cast(sii_opaque, 19));

    /*
      0
      --1
      --2
      ----3
      ----4
      --5
      --6
    */
    FTree_SetRoot(tree, item[0]);                 SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[0])) == 3);
    FTree_ChainChildLast(tree, item[0], item[1]); SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[1])) == 5);
    FTree_ChainChildLast(tree, item[0], item[2]); SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[2])) == 7);
    FTree_ChainChildLast(tree, item[2], item[3]); SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[3])) == 11);
    FTree_ChainChildLast(tree, item[2], item[4]); SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[4])) == 13);
    FTree_ChainChildLast(tree, item[0], item[5]); SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[5])) == 17);
    FTree_ChainChildLast(tree, item[0], item[6]); SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[6])) == 19);

    item[0] = FTree_ResizeItem(tree, item[0], sii_sizeof(sii_int) * 19, sii_sizeof(sii_int) * 3); SII_ASSERT(item[0]);
    item[1] = FTree_ResizeItem(tree, item[1], sii_sizeof(sii_int) * 17, sii_sizeof(sii_int) * 5); SII_ASSERT(item[1]);
    item[2] = FTree_ResizeItem(tree, item[2], sii_sizeof(sii_int) * 13, sii_sizeof(sii_int) * 7); SII_ASSERT(item[2]);
    item[3] = FTree_ResizeItem(tree, item[3], sii_sizeof(sii_int) * 11, sii_sizeof(sii_int) * 11); SII_ASSERT(item[3]);
    item[4] = FTree_ResizeItem(tree, item[4], sii_sizeof(sii_int) * 7, sii_sizeof(sii_int) * 13); SII_ASSERT(item[4]);
    item[5] = FTree_ResizeItem(tree, item[5], sii_sizeof(sii_int) * 5, sii_sizeof(sii_int) * 17); SII_ASSERT(item[5]);
    item[6] = FTree_ResizeItem(tree, item[6], sii_sizeof(sii_int) * 3, sii_sizeof(sii_int) * 19); SII_ASSERT(item[6]);

    test_tree_dump2(tree, FTree_Root(tree), 0);
    SII_UT_ASSERT(test_tree_traverse_init(&trav, tree));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 0, 0));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 1));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 2));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 3));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 2, 4));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 5));
    SII_UT_ASSERT(test_tree_traverse_next(&trav, 1, 6));

    SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[0])) == 3);
    SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[1])) == 5);
    SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[2])) == 7);
    SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[3])) == 11);
    SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[4])) == 13);
    SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[5])) == 17);
    SII_UT_ASSERT(sii_reint_cast(sii_int, FTree_GetItemUserData(tree, item[6])) == 19);

    for (i = 0; i < SII_ARRAYSIZE(item); i++) {
        FTree_Unchain(tree, item[i]);
        FTree_DeleteItem(tree, item[i]);
    }

    FTree_Finalize(tree);
    FVarBag_Finalize(varbag);
}


/*         */
/* HashMap */
/*         */

static sii_int
test_hashmap_trivial_chars_hash(void *in_key)
{
    sii_char *key;

    key = sii_reint_cast(sii_char *, in_key);
    return sii_reint_cast(sii_int, *key);
}

static sii_int
test_hashmap_trivial_chars_ac_hash(void *in_key)
{
    sii_char *key;

    key = sii_reint_cast(sii_char *, in_key);
    return sii_reint_cast(sii_int, *key);
}

static sii_int
test_hashmap_trivial_chars_uc_hash(void *in_key)
{
    sii_wchar *key;

    key = sii_reint_cast(sii_wchar *, in_key);
    return sii_reint_cast(sii_int, *key);
}

static sii_bool
test_hashmap_chars_eq(void *in_s, void *in_t)
{
    sii_char *s, *t;

    s = sii_reint_cast(sii_char *, in_s);
    t = sii_reint_cast(sii_char *, in_t);
    while (*s == *t) {
        if (*s == 0)
            return sii_true;
        s++; t++;
    }
    return sii_false;
}

static sii_bool
test_hashmap_chars_ac_ac_eq(void *in_s, void *in_t)
{
    sii_char *s, *t;

    s = sii_reint_cast(sii_char *, in_s);
    t = sii_reint_cast(sii_char *, in_t);
    while (*s == *t) {
        if (*s == '\0')
            return sii_true;
        s++; t++;
    }
    return sii_false;
}

static sii_bool
test_hashmap_chars_ac_uc_eq(void *in_s, void *in_t)
{
    sii_char *s;
    sii_wchar *t;

    s = sii_reint_cast(sii_char *, in_s);
    t = sii_reint_cast(sii_wchar *, in_t);
    while (*s == *t) {
        if (*s == '\0')
            return sii_true;
        s++; t++;
    }
    return sii_false;
}

static void
test_hashmap_use_unuse_none(void *in_xxx)
{
}

#define FNV1a32_OFFSET_BASIS 0x811c9dc5
#define FNV1a32_PRIME 0x01000193
#define FNV1a32_OP(hash, value) (((hash) ^ ((value) & 0xff)) * FNV1a32_PRIME)

static sii_int
test_hashmap_number_hash(void *in_key)
{
    sii_word value, hash;
    sii_int i;

    value = sii_reint_cast(sii_word, sii_reint_cast(sii_addr_word, in_key) & SII_WORD_MAX);
    hash = FNV1a32_OFFSET_BASIS;
    for (i = 0; i < sii_sizeof(sii_word); i++) {
        hash = FNV1a32_OP(hash, value);
        value >>= 8;
    }
    return sii_reint_cast(sii_int, hash);
}

static sii_bool
test_hashmap_number_eq(void *in_key0, void *in_key1)
{
    return in_key0 == in_key1;
}

/* FVarBagHashMap */

SII_PRIVATE SII_ROM FVarBagHashMapTraits cVarBagHashMapTraits0 = {
    test_hashmap_trivial_chars_hash,
    test_hashmap_trivial_chars_hash,
    test_hashmap_chars_eq,
    test_hashmap_chars_eq,
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
};

SII_PRIVATE SII_ROM FVarBagHashMapTraits cVarBagHashMapTraits1 = {
    test_hashmap_trivial_chars_ac_hash,
    test_hashmap_trivial_chars_uc_hash,
    test_hashmap_chars_ac_ac_eq,
    test_hashmap_chars_ac_uc_eq,
    test_hashmap_use_unuse_none,
    test_hashmap_use_unuse_none,
    test_hashmap_use_unuse_none,
    test_hashmap_use_unuse_none,
};

SII_PRIVATE SII_ROM FVarBagHashMapTraits cVarBagHashMapTraits2 = {
    test_hashmap_number_hash,
    test_hashmap_number_hash,
    test_hashmap_number_eq,
    test_hashmap_number_eq,
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
};

static sii_int
test_varbaghashmap_count_hashpair(FVarBagHashMap *in_hm)
{
    FVarBagHashMapIter iter;
    sii_int n;

    n = 0;
    FVarBagHashMap_IterHead(in_hm, &iter);
    while (FVarBagHashMap_IterValid(in_hm, &iter)) {
        SII_UT_ASSERT(FVarBagHashMap_IterPeekHashPairHolder(in_hm, &iter));
        n++;
        FVarBagHashMap_IterNext(in_hm, &iter);
    }
    return n;
}

SII_UT_TESTCASE(sii_nil) void
test_varbaghashmap_0001(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FVarBagHashMap hm;
    FVarBagHashPair *pair;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FVarBagHashMap_Initialize(&hm, &varbag, &cVarBagHashMapTraits0, 7));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("one"), SII_T("un")));
    pair = FVarBagHashMap_Find(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FVarBagHashMap_Find(&hm, SII_T("two"));
    SII_UT_ASSERT(!pair);
    SII_UT_ASSERT(test_varbaghashmap_count_hashpair(&hm) == 1);
    FVarBagHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_varbaghashmap_0002(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FVarBagHashMap hm;
    FVarBagHashPair *pair;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FVarBagHashMap_Initialize(&hm, &varbag, &cVarBagHashMapTraits0, 7));
    SII_UT_ASSERT(test_varbaghashmap_count_hashpair(&hm) == 0);
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("one"), SII_T("un")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("two"), SII_T("deux")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("three"), SII_T("trois")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("four"), SII_T("quatre")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("five"), SII_T("cinq")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("six"), SII_T("six")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("seven"), SII_T("sept")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("eight"), SII_T("huit")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("nine"), SII_T("neuf")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("ten"), SII_T("dix")));
    pair = FVarBagHashMap_Find(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    SII_UT_ASSERT(test_varbaghashmap_count_hashpair(&hm) == 10);
    FVarBagHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_varbaghashmap_0003(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FVarBagHashMap hm;
    FVarBagHashPair *pair;
    sii_wchar uc_one[] = {'o', 'n', 'e', '\0'};
    sii_wchar uc_two[] = {'t', 'w', 'o', '\0'};
    sii_wchar uc_three[] = {'t', 'h', 'r', 'e', 'e', '\0'};

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FVarBagHashMap_Initialize(&hm, &varbag, &cVarBagHashMapTraits1, 7));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("one"), SII_T("un")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("two"), SII_T("deux")));
    SII_VERIFY(FVarBagHashMap_Insert(&hm, SII_T("three"), SII_T("trois")));
    SII_UT_ASSERT(test_varbaghashmap_count_hashpair(&hm) == 3);

    pair = FVarBagHashMap_FindByItemKey(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FVarBagHashMap_FindByArgKey(&hm, uc_one);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FVarBagHashMap_FindByItemKey(&hm, SII_T("two"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'd');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'e');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'x');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == '\0');
    pair = FVarBagHashMap_FindByArgKey(&hm, uc_two);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'd');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'e');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'x');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == '\0');
    pair = FVarBagHashMap_FindByItemKey(&hm, SII_T("three"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 't');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'r');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'o');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'i');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == 's');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[5] == '\0');
    pair = FVarBagHashMap_FindByArgKey(&hm, uc_three);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 't');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'r');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'o');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'i');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == 's');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[5] == '\0');

    FVarBagHashMap_RemoveByItemKey(&hm, SII_T("one"));
    SII_UT_ASSERT(test_varbaghashmap_count_hashpair(&hm) == 2);
    FVarBagHashMap_RemoveByArgKey(&hm, uc_two);
    SII_UT_ASSERT(test_varbaghashmap_count_hashpair(&hm) == 1);
    FVarBagHashMap_Remove(&hm, uc_three);
    SII_UT_ASSERT(test_varbaghashmap_count_hashpair(&hm) == 0);
    FVarBagHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

#define FVarBagHashMap_NUMBER_HASH_TABLE_SIZE  13
#define FVarBagHashMap_NUMBER_HASH_PAIR_SIZE 2001

SII_UT_TESTCASE(sii_nil) void
test_varbaghashmap_0004(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FVarBagHashMap hm;
    FVarBagHashMapIter iter;
    FVarBagHashPair *pair;
    sii_int i, x, y;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FVarBagHashMap_Initialize(&hm, &varbag, &cVarBagHashMapTraits2, FVarBagHashMap_NUMBER_HASH_TABLE_SIZE));

    /* remove all */
    for (i = 0; i < FVarBagHashMap_NUMBER_HASH_PAIR_SIZE; i++) {
        SII_VERIFY(FVarBagHashMap_Insert(&hm, sii_reint_cast(void *, i), sii_reint_cast(void *, i)));
    }
    x = 0;
    FVarBagHashMap_IterHead(&hm, &iter);
    while (FVarBagHashMap_IterValid(&hm, &iter)) {
        x++;
        FVarBagHashMap_IterRemove(&hm, &iter);
    }
    SII_UT_ASSERT(x == FVarBagHashMap_NUMBER_HASH_PAIR_SIZE && test_varbaghashmap_count_hashpair(&hm) == 0);

    /* remove even numbers */
    for (i = 0; i < FVarBagHashMap_NUMBER_HASH_PAIR_SIZE; i++) {
        SII_VERIFY(FVarBagHashMap_Insert(&hm, sii_reint_cast(void *, i), sii_reint_cast(void *, i)));
    }
    x = 0; y = 0;
    FVarBagHashMap_IterHead(&hm, &iter);
    while (FVarBagHashMap_IterValid(&hm, &iter)) {
        pair = FVarBagHashMap_IterPeekHashPair(&hm, &iter);
        if ((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 0) {
            x++;
            FVarBagHashMap_IterRemove(&hm, &iter);
        } else {
            y++;
            FVarBagHashMap_IterNext(&hm, &iter);
        }
    }
    SII_UT_ASSERT(x + y == FVarBagHashMap_NUMBER_HASH_PAIR_SIZE);
    y = 0;
    FVarBagHashMap_IterHead(&hm, &iter);
    while (FVarBagHashMap_IterValid(&hm, &iter)) {
        pair = FVarBagHashMap_IterPeekHashPair(&hm, &iter);
        SII_UT_ASSERT((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 1);
        y++;
        FVarBagHashMap_IterRemove(&hm, &iter);
    }
    SII_UT_ASSERT(x + y == FVarBagHashMap_NUMBER_HASH_PAIR_SIZE && test_varbaghashmap_count_hashpair(&hm) == 0);

    /* remove odd numbers */
    for (i = 0; i < FVarBagHashMap_NUMBER_HASH_PAIR_SIZE; i++) {
        SII_VERIFY(FVarBagHashMap_Insert(&hm, sii_reint_cast(void *, i), sii_reint_cast(void *, i)));
    }
    x = 0; y = 0;
    FVarBagHashMap_IterHead(&hm, &iter);
    while (FVarBagHashMap_IterValid(&hm, &iter)) {
        pair = FVarBagHashMap_IterPeekHashPair(&hm, &iter);
        if ((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 1) {
            x++;
            FVarBagHashMap_IterRemove(&hm, &iter);
        } else {
            y++;
            FVarBagHashMap_IterNext(&hm, &iter);
        }
    }
    SII_UT_ASSERT(x + y == FVarBagHashMap_NUMBER_HASH_PAIR_SIZE);
    y = 0;
    FVarBagHashMap_IterHead(&hm, &iter);
    while (FVarBagHashMap_IterValid(&hm, &iter)) {
        pair = FVarBagHashMap_IterPeekHashPair(&hm, &iter);
        SII_UT_ASSERT((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 0);
        y++;
        FVarBagHashMap_IterRemove(&hm, &iter);
    }
    SII_UT_ASSERT(x + y == FVarBagHashMap_NUMBER_HASH_PAIR_SIZE && test_varbaghashmap_count_hashpair(&hm) == 0);

    FVarBagHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

/* FBinTreeHashMap */

SII_PRIVATE SII_ROM FBinTreeHashMapTraits cBinTreeHashMapTraits0 = {
    test_hashmap_trivial_chars_hash,
    test_hashmap_trivial_chars_hash,
    test_hashmap_chars_eq,
    test_hashmap_chars_eq,
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
};

SII_PRIVATE SII_ROM FBinTreeHashMapTraits cBinTreeHashMapTraits1 = {
    test_hashmap_trivial_chars_ac_hash,
    test_hashmap_trivial_chars_uc_hash,
    test_hashmap_chars_ac_ac_eq,
    test_hashmap_chars_ac_uc_eq,
    test_hashmap_use_unuse_none,
    test_hashmap_use_unuse_none,
    test_hashmap_use_unuse_none,
    test_hashmap_use_unuse_none,
};

SII_PRIVATE SII_ROM FBinTreeHashMapTraits cBinTreeHashMapTraits2 = {
    test_hashmap_number_hash,
    test_hashmap_number_hash,
    test_hashmap_number_eq,
    test_hashmap_number_eq,
    sii_nil,
    sii_nil,
    sii_nil,
    sii_nil,
};

static sii_int
test_bintreehashmap_count_hashpair(FBinTreeHashMap *in_hm)
{
    FBinTreeHashMapIter iter;
    sii_int n;

    n = 0;
    FBinTreeHashMap_IterHead(in_hm, &iter);
    while (FBinTreeHashMap_IterValid(in_hm, &iter)) {
        SII_UT_ASSERT(FBinTreeHashMap_IterPeekHashPairHolder(in_hm, &iter));
        n++;
        FBinTreeHashMap_IterNext(in_hm, &iter);
    }
    return n;
}

SII_UT_TESTCASE(sii_nil) void
test_bintreehashmap_0001(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FBinTreeHashMap hm;
    FBinTreeHashPair *pair;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBinTreeHashMap_Initialize(&hm, &varbag, &cBinTreeHashMapTraits0, 7));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("one"), SII_T("un")));
    pair = FBinTreeHashMap_Find(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FBinTreeHashMap_Find(&hm, SII_T("two"));
    SII_UT_ASSERT(!pair);
    SII_UT_ASSERT(test_bintreehashmap_count_hashpair(&hm) == 1);
    FBinTreeHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_bintreehashmap_0002(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FBinTreeHashMap hm;
    FBinTreeHashPair *pair;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBinTreeHashMap_Initialize(&hm, &varbag, &cBinTreeHashMapTraits0, 7));
    SII_UT_ASSERT(test_bintreehashmap_count_hashpair(&hm) == 0);
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("one"), SII_T("un")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("two"), SII_T("deux")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("three"), SII_T("trois")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("four"), SII_T("quatre")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("five"), SII_T("cinq")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("six"), SII_T("six")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("seven"), SII_T("sept")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("eight"), SII_T("huit")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("nine"), SII_T("neuf")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("ten"), SII_T("dix")));
    pair = FBinTreeHashMap_Find(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    SII_UT_ASSERT(test_bintreehashmap_count_hashpair(&hm) == 10);
    FBinTreeHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

SII_UT_TESTCASE(sii_nil) void
test_bintreehashmap_0003(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FBinTreeHashMap hm;
    FBinTreeHashPair *pair;
    sii_wchar uc_one[] = {'o', 'n', 'e', '\0'};
    sii_wchar uc_two[] = {'t', 'w', 'o', '\0'};
    sii_wchar uc_three[] = {'t', 'h', 'r', 'e', 'e', '\0'};

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBinTreeHashMap_Initialize(&hm, &varbag, &cBinTreeHashMapTraits1, 7));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("one"), SII_T("un")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("two"), SII_T("deux")));
    SII_VERIFY(FBinTreeHashMap_Insert(&hm, SII_T("three"), SII_T("trois")));
    SII_UT_ASSERT(test_bintreehashmap_count_hashpair(&hm) == 3);

    pair = FBinTreeHashMap_FindByItemKey(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FBinTreeHashMap_FindByArgKey(&hm, uc_one);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FBinTreeHashMap_FindByItemKey(&hm, SII_T("two"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'd');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'e');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'x');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == '\0');
    pair = FBinTreeHashMap_FindByArgKey(&hm, uc_two);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'd');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'e');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'x');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == '\0');
    pair = FBinTreeHashMap_FindByItemKey(&hm, SII_T("three"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 't');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'r');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'o');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'i');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == 's');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[5] == '\0');
    pair = FBinTreeHashMap_FindByArgKey(&hm, uc_three);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 't');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'r');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'o');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'i');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == 's');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[5] == '\0');

    FBinTreeHashMap_RemoveByItemKey(&hm, SII_T("one"));
    SII_UT_ASSERT(test_bintreehashmap_count_hashpair(&hm) == 2);
    FBinTreeHashMap_RemoveByArgKey(&hm, uc_two);
    SII_UT_ASSERT(test_bintreehashmap_count_hashpair(&hm) == 1);
    FBinTreeHashMap_Remove(&hm, uc_three);
    SII_UT_ASSERT(test_bintreehashmap_count_hashpair(&hm) == 0);
    FBinTreeHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

#define FBinTreeHashMap_NUMBER_HASH_TABLE_SIZE     3
#define FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE  10001

SII_UT_TESTCASE(sii_nil) void
test_bintreehashmap_0004(utFTestFixture *in_fixture)
{
    FVarBag varbag;
    FBinTreeHashMap hm;
    FBinTreeHashMapIter iter;
    FBinTreeHashPair *pair;
    sii_int i, x, y;

    SII_VERIFY(FVarBag_Initialize(&varbag));
    SII_VERIFY(FBinTreeHashMap_Initialize(&hm, &varbag, &cBinTreeHashMapTraits2, FBinTreeHashMap_NUMBER_HASH_TABLE_SIZE));

    /* remove all */
    for (i = 0; i < FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE; i++) {
        SII_VERIFY(FBinTreeHashMap_Insert(&hm, sii_reint_cast(void *, i), sii_reint_cast(void *, i)));
    }
    x = 0;
    FBinTreeHashMap_IterHead(&hm, &iter);
    while (FBinTreeHashMap_IterValid(&hm, &iter)) {
        x++;
        FBinTreeHashMap_IterRemove(&hm, &iter);
    }
    SII_UT_ASSERT(x == FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE && test_bintreehashmap_count_hashpair(&hm) == 0);

    /* remove even numbers */
    for (i = 0; i < FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE; i++) {
        SII_VERIFY(FBinTreeHashMap_Insert(&hm, sii_reint_cast(void *, i), sii_reint_cast(void *, i)));
    }
    x = 0; y = 0;
    FBinTreeHashMap_IterHead(&hm, &iter);
    while (FBinTreeHashMap_IterValid(&hm, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&hm, &iter);
        if ((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 0) {
            x++;
            FBinTreeHashMap_IterRemove(&hm, &iter);
        } else {
            y++;
            FBinTreeHashMap_IterNext(&hm, &iter);
        }
    }
    SII_UT_ASSERT(x + y == FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE);
    y = 0;
    FBinTreeHashMap_IterHead(&hm, &iter);
    while (FBinTreeHashMap_IterValid(&hm, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&hm, &iter);
        SII_UT_ASSERT((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 1);
        y++;
        FBinTreeHashMap_IterRemove(&hm, &iter);
    }
    SII_UT_ASSERT(x + y == FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE && test_bintreehashmap_count_hashpair(&hm) == 0);

    /* remove odd numbers */
    for (i = 0; i < FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE; i++) {
        SII_VERIFY(FBinTreeHashMap_Insert(&hm, sii_reint_cast(void *, i), sii_reint_cast(void *, i)));
    }
    x = 0; y = 0;
    FBinTreeHashMap_IterHead(&hm, &iter);
    while (FBinTreeHashMap_IterValid(&hm, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&hm, &iter);
        if ((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 1) {
            x++;
            FBinTreeHashMap_IterRemove(&hm, &iter);
        } else {
            y++;
            FBinTreeHashMap_IterNext(&hm, &iter);
        }
    }
    SII_UT_ASSERT(x + y == FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE);
    y = 0;
    FBinTreeHashMap_IterHead(&hm, &iter);
    while (FBinTreeHashMap_IterValid(&hm, &iter)) {
        pair = FBinTreeHashMap_IterPeekHashPair(&hm, &iter);
        SII_UT_ASSERT((sii_reint_cast(sii_int, pair->fItemKey) % 2) == 0);
        y++;
        FBinTreeHashMap_IterRemove(&hm, &iter);
    }
    SII_UT_ASSERT(x + y == FBinTreeHashMap_NUMBER_HASH_PAIR_SIZE && test_bintreehashmap_count_hashpair(&hm) == 0);

    FBinTreeHashMap_Finalize(&hm);
    FVarBag_Finalize(&varbag);
}

/* FHashMap */

sii_int
test_hashmap_count_hashpair(FHashMap *in_hm)
{
    FHashMapIterator iterator;
    sii_int count;
    void *item_key, *value;

    count = 0;
    FHashMapIterator_Initialize(&iterator, in_hm);
    while (FHashMapIterator_HasNext(&iterator)) {
        FHashMapIterator_Next(&iterator, &item_key, &value);
        count++;
    }
    FHashMapIterator_Finalize(&iterator);
    return count;
}

SII_UT_TESTCASE(sii_nil) void
test_hashmap_0001(utFTestFixture *in_fixture)
{
    sii_bool ok;
    FHashMapTraits traits;
    FHashMap hm;
    FHashPair *pair;

    traits.fHashCodeByItemKeyProc = test_hashmap_trivial_chars_hash;
    traits.fHashCodeByArgKeyProc = test_hashmap_trivial_chars_hash;
    traits.fEqualByItemKeyProc = test_hashmap_chars_eq;
    traits.fEqualByArgKeyProc = test_hashmap_chars_eq;
    traits.fUseItemKeyProc = sii_nil;
    traits.fUnuseItemKeyProc = sii_nil;
    traits.fDeleteItemKeyProc = sii_nil;
    traits.fUseValueProc = sii_nil;
    traits.fUnuseValueProc = sii_nil;
    traits.fDeleteValueProc = sii_nil;
    ok = FHashMap_Initialize(&hm, &traits, 7);
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("one"), SII_T("un"));
    SII_UT_ASSERT(ok);
    pair = FHashMap_Find(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FHashMap_Find(&hm, SII_T("two"));
    SII_UT_ASSERT(!pair);
    FHashMap_Finalize(&hm);
}

SII_UT_TESTCASE(sii_nil) void
test_hashmap_0002(utFTestFixture *in_fixture)
{
    sii_bool ok;
    FHashMapTraits traits;
    FHashMap hm;
    FHashPair *pair;

    traits.fHashCodeByItemKeyProc = test_hashmap_trivial_chars_hash;
    traits.fHashCodeByArgKeyProc = test_hashmap_trivial_chars_hash;
    traits.fEqualByItemKeyProc = test_hashmap_chars_eq;
    traits.fEqualByArgKeyProc = test_hashmap_chars_eq;
    traits.fUseItemKeyProc = sii_nil;
    traits.fUnuseItemKeyProc = sii_nil;
    traits.fDeleteItemKeyProc = sii_nil;
    traits.fUseValueProc = sii_nil;
    traits.fDeleteValueProc = sii_nil;
    ok = FHashMap_Initialize(&hm, &traits, 7);
    SII_UT_ASSERT(ok);
    SII_UT_ASSERT(test_hashmap_count_hashpair(&hm) == 0);
    ok = FHashMap_Insert(&hm, SII_T("one"), SII_T("un"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("two"), SII_T("deux"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("three"), SII_T("trois"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("four"), SII_T("quatre"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("five"), SII_T("cinq"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("six"), SII_T("six"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("seven"), SII_T("sept"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("eight"), SII_T("huit"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("nine"), SII_T("neuf"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("ten"), SII_T("dix"));
    SII_UT_ASSERT(ok);
    pair = FHashMap_Find(&hm, SII_T("one"));
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    SII_UT_ASSERT(test_hashmap_count_hashpair(&hm) == 10);

    FHashMap_Finalize(&hm);
}

SII_UT_TESTCASE(sii_nil) void
test_hashmap_0003(utFTestFixture *in_fixture)
{
    sii_bool ok;
    FHashMapTraits traits;
    FHashMap hm;
    FHashPair *pair;
    sii_int hash_index;
    sii_wchar uc_one[] = {'o', 'n', 'e', '\0'};
    sii_wchar uc_two[] = {'t', 'w', 'o', '\0'};
    sii_wchar uc_three[] = {'t', 'h', 'r', 'e', 'e', '\0'};

    traits.fHashCodeByItemKeyProc = test_hashmap_trivial_chars_ac_hash;
    traits.fHashCodeByArgKeyProc = test_hashmap_trivial_chars_uc_hash;
    traits.fEqualByItemKeyProc = test_hashmap_chars_ac_ac_eq;
    traits.fEqualByArgKeyProc = test_hashmap_chars_ac_uc_eq;
    traits.fUseItemKeyProc = test_hashmap_use_unuse_none;
    traits.fUnuseItemKeyProc = test_hashmap_use_unuse_none;
    traits.fDeleteItemKeyProc = test_hashmap_use_unuse_none;
    traits.fUseValueProc = test_hashmap_use_unuse_none;
    traits.fUnuseValueProc = test_hashmap_use_unuse_none;
    traits.fDeleteValueProc = test_hashmap_use_unuse_none;
    ok = FHashMap_Initialize(&hm, &traits, 7);
    SII_UT_ASSERT(ok);

    ok = FHashMap_Insert(&hm, SII_T("one"), SII_T("un"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("two"), SII_T("deux"));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Insert(&hm, SII_T("three"), SII_T("trois"));
    SII_UT_ASSERT(ok);

    SII_UT_ASSERT(test_hashmap_count_hashpair(&hm) == 3);

    pair = FHashMap_FindByItemKey(&hm, SII_T("one"), &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');
    pair = FHashMap_FindByArgKey(&hm, uc_one, &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'n');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == '\0');

    pair = FHashMap_FindByItemKey(&hm, SII_T("two"), &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'd');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'e');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'x');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == '\0');
    pair = FHashMap_FindByArgKey(&hm, uc_two, &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 'd');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'e');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'u');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'x');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == '\0');

    pair = FHashMap_FindByItemKey(&hm, SII_T("three"), &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 't');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'r');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'o');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'i');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == 's');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[5] == '\0');
    pair = FHashMap_FindByArgKey(&hm, uc_three, &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[0] == 't');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[1] == 'r');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[2] == 'o');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[3] == 'i');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[4] == 's');
    SII_UT_ASSERT(sii_reint_cast(sii_char *, pair->fValue)[5] == '\0');

    ok = FHashMap_Set(&hm, SII_T("one"), sii_reint_cast(void *, 1));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Set(&hm, SII_T("two"), sii_reint_cast(void *, 2));
    SII_UT_ASSERT(ok);
    ok = FHashMap_Set(&hm, SII_T("three"), sii_reint_cast(void *, 3));
    SII_UT_ASSERT(ok);

    SII_UT_ASSERT(test_hashmap_count_hashpair(&hm) == 3);

    pair = FHashMap_FindByItemKey(&hm, SII_T("one"), &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_int, pair->fValue) == 1);
    pair = FHashMap_FindByArgKey(&hm, uc_one, &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_int, pair->fValue) == 1);

    pair = FHashMap_FindByItemKey(&hm, SII_T("two"), &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_int, pair->fValue) == 2);
    pair = FHashMap_FindByArgKey(&hm, uc_two, &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_int, pair->fValue) == 2);

    pair = FHashMap_FindByItemKey(&hm, SII_T("three"), &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_int, pair->fValue) == 3);
    pair = FHashMap_FindByArgKey(&hm, uc_three, &hash_index);
    SII_UT_ASSERT(pair);
    SII_UT_ASSERT(sii_reint_cast(sii_int, pair->fValue) == 3);

    FHashMap_RemoveByItemKey(&hm, SII_T("one"));
    SII_UT_ASSERT(test_hashmap_count_hashpair(&hm) == 2);
    FHashMap_RemoveByArgKey(&hm, uc_two);
    SII_UT_ASSERT(test_hashmap_count_hashpair(&hm) == 1);
    FHashMap_Remove(&hm, uc_three);
    SII_UT_ASSERT(test_hashmap_count_hashpair(&hm) == 0);

    FHashMap_Finalize(&hm);
}
