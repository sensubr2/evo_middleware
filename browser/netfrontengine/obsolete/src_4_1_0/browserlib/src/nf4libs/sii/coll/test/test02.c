/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#define STATIC_IMPLEMENT
/*#define MEASURING_TIME*/
/*#define USE_COLL_LIST*/

#include <sii/unittest.h>
#include <sii/tiny_coll_tmpl.h>

#define PAGE_SIZE 4096
typedef struct FHoge_ FHoge;
struct FHoge_ {
    sii_int fDummy0;
    sii_char fDummy1[1999];
};

/*=========================================================================*/

#ifdef STATIC_IMPLEMENT
SII_TINY_STACK_X_STATIC(Hoge, FHoge, PAGE_SIZE);
SII_TINY_QUEUE_X_STATIC(Hoge, FHoge, PAGE_SIZE);
SII_TINY_ARRAY_X_STATIC(Hoge, FHoge, PAGE_SIZE);
#else
SII_TINY_STACK_X_INTERFACE(Hoge, FHoge, PAGE_SIZE);
SII_TINY_STACK_X_IMPLEMENT(Hoge, FHoge, PAGE_SIZE);
SII_TINY_QUEUE_X_INTERFACE(Hoge, FHoge, PAGE_SIZE);
SII_TINY_QUEUE_X_IMPLEMENT(Hoge, FHoge, PAGE_SIZE);
SII_TINY_ARRAY_X_INTERFACE(Hoge, FHoge, PAGE_SIZE);
SII_TINY_ARRAY_X_IMPLEMENT(Hoge, FHoge, PAGE_SIZE);
#endif

static void
test_tiny_stack(void)
{
    FTinyStackHoge stack;
    FHoge *hoge;

    FTinyStack_Initialize(&stack);

    /* push '0a' */
    hoge = FTinyStackHoge_Alloc(&stack);
    hoge->fDummy0 = 0;
    hoge->fDummy1[0] = 'a';
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 1) == sii_nil);

    /* push '1b' */
    hoge = FTinyStackHoge_Alloc(&stack);
    hoge->fDummy0 = 1;
    hoge->fDummy1[0] = 'b';
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 2) == sii_nil);

    /* push '2c' */
    hoge = FTinyStackHoge_Alloc(&stack);
    hoge->fDummy0 = 2;
    hoge->fDummy1[0] = 'c';
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 3) == sii_nil);

    /* push '3d' */
    hoge = FTinyStackHoge_Alloc(&stack);
    hoge->fDummy0 = 3;
    hoge->fDummy1[0] = 'd';
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 4) == sii_nil);

    /* push '4e' */
    hoge = FTinyStackHoge_Alloc(&stack);
    hoge->fDummy0 = 4;
    hoge->fDummy1[0] = 'e';
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 5) == sii_nil);

    /* pop '4e' */
    FTinyStackHoge_Dealloc(&stack);
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 4) == sii_nil);

    /* push '5f' */
    hoge = FTinyStackHoge_Alloc(&stack);
    hoge->fDummy0 = 5;
    hoge->fDummy1[0] = 'f';
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 5) == sii_nil);

    /* pop '5f' */
    FTinyStackHoge_Dealloc(&stack);
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 4) == sii_nil);

    /* pop '3d' */
    FTinyStackHoge_Dealloc(&stack);
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 3) == sii_nil);

    /* pop '2c' */
    FTinyStackHoge_Dealloc(&stack);
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 2) == sii_nil);

    /* pop '1b' */
    FTinyStackHoge_Dealloc(&stack);
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 1) == sii_nil);

    /* pop '0a' */
    FTinyStackHoge_Dealloc(&stack);
    hoge = FTinyStack_Inquire(&stack);
    SII_UT_ASSERT(hoge == sii_nil);
    SII_UT_ASSERT(FTinyStackHoge_InquireX(&stack, 0) == sii_nil);

    FTinyStack_Finalize(&stack); /* In fact, it's unnecessary. Because the stack is empty. */
}

static void
test_tiny_queue(void)
{
    FTinyQueueHoge queue;
    FHoge *hoge;

    FTinyQueue_Initialize(&queue);

    /* enqueue '0a' */
    hoge = FTinyQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 0;
    hoge->fDummy1[0] = 'a';
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 1) == sii_nil);

    /* enqueue '1b' */
    hoge = FTinyQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 1;
    hoge->fDummy1[0] = 'b';
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 2) == sii_nil);

    /* enqueue '2c' */
    hoge = FTinyQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 2;
    hoge->fDummy1[0] = 'c';
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 3) == sii_nil);

    /* enqueue '3d' */
    hoge = FTinyQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 3;
    hoge->fDummy1[0] = 'd';
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 4) == sii_nil);

    /* enqueue '4e' */
    hoge = FTinyQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 4;
    hoge->fDummy1[0] = 'e';
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyQueueHoge_InquireX(&queue, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 5) == sii_nil);

    /* dequeue '0a' */
    FTinyQueueHoge_Dealloc(&queue);
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 4) == sii_nil);

    /* enqueue '5f' */
    hoge = FTinyQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 5;
    hoge->fDummy1[0] = 'f';
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FTinyQueueHoge_InquireX(&queue, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 5) == sii_nil);

    /* dequeue '1b' */
    FTinyQueueHoge_Dealloc(&queue);
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FTinyQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 4) == sii_nil);

    /* dequeue '2c' */
    FTinyQueueHoge_Dealloc(&queue);
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FTinyQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 3) == sii_nil);

    /* dequeue '3d' */
    FTinyQueueHoge_Dealloc(&queue);
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FTinyQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 2) == sii_nil);

    /* dequeue '4e' */
    FTinyQueueHoge_Dealloc(&queue);
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    hoge = FTinyQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 1) == sii_nil);

    /* dequeue '5f' */
    FTinyQueueHoge_Dealloc(&queue);
    hoge = FTinyQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge == sii_nil);
    SII_UT_ASSERT(FTinyQueueHoge_InquireX(&queue, 0) == sii_nil);

    FTinyQueue_Finalize(&queue); /* In fact, it's unnecessary. Because the queue is empty. */
}

static void
test_tiny_array(void)
{
    FTinyArrayHoge array;
    FHoge *hoge;

    FTinyArray_Initialize(&array);

    /* append '0a' */
    hoge = FTinyArrayHoge_Alloc(&array);
    hoge->fDummy0 = 0;
    hoge->fDummy1[0] = 'a';
    hoge = FTinyArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FTinyArrayHoge_InquireX(&array, 1) == sii_nil);

    /* append '1b' */
    hoge = FTinyArrayHoge_Alloc(&array);
    hoge->fDummy0 = 1;
    hoge->fDummy1[0] = 'b';
    hoge = FTinyArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    SII_UT_ASSERT(FTinyArrayHoge_InquireX(&array, 2) == sii_nil);

    /* append '2c' */
    hoge = FTinyArrayHoge_Alloc(&array);
    hoge->fDummy0 = 2;
    hoge->fDummy1[0] = 'c';
    hoge = FTinyArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyArrayHoge_InquireX(&array, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    SII_UT_ASSERT(FTinyArrayHoge_InquireX(&array, 3) == sii_nil);

    /* append '3d' */
    hoge = FTinyArrayHoge_Alloc(&array);
    hoge->fDummy0 = 3;
    hoge->fDummy1[0] = 'd';
    hoge = FTinyArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyArrayHoge_InquireX(&array, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyArrayHoge_InquireX(&array, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    SII_UT_ASSERT(FTinyArrayHoge_InquireX(&array, 4) == sii_nil);

    /* append '4e' */
    hoge = FTinyArrayHoge_Alloc(&array);
    hoge->fDummy0 = 4;
    hoge->fDummy1[0] = 'e';
    hoge = FTinyArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FTinyArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FTinyArrayHoge_InquireX(&array, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FTinyArrayHoge_InquireX(&array, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FTinyArrayHoge_InquireX(&array, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    SII_UT_ASSERT(FTinyArrayHoge_InquireX(&array, 5) == sii_nil);

    FTinyArray_Finalize(&array);
}

/*=========================================================================*/

#ifdef USE_COLL_LIST

#include <sii/coll.h>

struct FListStack_ {
    FVarBag fVarBag;
    FList fList;
};
typedef struct FListStack_ FListStack;

#define FListStack_Inquire(self) FList_Last(&((self)->fList))
#define FListStack_Dealloc(self) FList_DeleteItem(&((self)->fList), FList_Last(&((self)->fList)))
#define FListStack_Finalize(self) (FList_Finalize(&((self)->fList)), FVarBag_Finalize(&((self)->fVarBag)))

static sii_bool
FListStack_Initialize(FListStack *self)
{
    if (FVarBag_Initialize(&(self->fVarBag))) {
        if (FList_Initialize(&(self->fList), &(self->fVarBag))) {
            return sii_true;
        }
        FVarBag_Finalize(&(self->fVarBag));
    }
    return sii_false;
}

static void *
FListStackHoge_Alloc(FListStack *self)
{
    FHoge *item;

    item = FList_NewItem(&(self->fList), sii_sizeof(FHoge));
    if (item) {
        FList_Append(&(self->fList), item);
    }
    return item;
}

static FHoge *
FListStackHoge_InquireX(FListStack *self, sii_int in_index)
{
    FHoge *item;

    item = FList_Last(&(self->fList));
    while (in_index-- > 0) {
        item = FList_Prev(&(self->fList), item);
        if (item == sii_nil) {
            break;
        }
    }
    return item;
}

struct FListQueue_ {
    FVarBag fVarBag;
    FList fList;
};
typedef struct FListQueue_ FListQueue;

#define FListQueue_Inquire(self) FList_First(&((self)->fList))
#define FListQueue_Dealloc(self) FList_DeleteItem(&((self)->fList), FList_First(&((self)->fList)))
#define FListQueue_Finalize(self) (FList_Finalize(&((self)->fList)), FVarBag_Finalize(&((self)->fVarBag)))

static sii_bool
FListQueue_Initialize(FListQueue *self)
{
    if (FVarBag_Initialize(&(self->fVarBag))) {
        if (FList_Initialize(&(self->fList), &(self->fVarBag))) {
            return sii_true;
        }
        FVarBag_Finalize(&(self->fVarBag));
    }
    return sii_false;
}

static FHoge *
FListQueueHoge_Alloc(FListQueue *self)
{
    FHoge *item;

    item = FList_NewItem(&(self->fList), sii_sizeof(FHoge));
    if (item) {
        FList_Append(&(self->fList), item);
    }
    return item;
}

static FHoge *
FListQueueHoge_InquireX(FListQueue *self, sii_int in_index)
{
    FHoge *item;

    item = FList_First(&(self->fList));
    while (in_index-- > 0) {
        item = FList_Next(&(self->fList), item);
        if (item == sii_nil) {
            break;
        }
    }
    return item;
}

struct FListArray_ {
    FVarBag fVarBag;
    FList fList;
};
typedef struct FListArray_ FListArray;

#define FListArray_Finalize(self) (FList_Finalize(&((self)->fList)), FVarBag_Finalize(&((self)->fVarBag)))

static sii_bool
FListArray_Initialize(FListArray *self)
{
    if (FVarBag_Initialize(&(self->fVarBag))) {
        if (FList_Initialize(&(self->fList), &(self->fVarBag))) {
            return sii_true;
        }
        FVarBag_Finalize(&(self->fVarBag));
    }
    return sii_false;
}

static FHoge *
FListArrayHoge_Alloc(FListArray *self)
{
    FHoge *item;

    item = FList_NewItem(&(self->fList), sii_sizeof(FHoge));
    if (item) {
        FList_Append(&(self->fList), item);
    }
    return item;
}

static FHoge *
FListArrayHoge_InquireX(FListArray *self, sii_int in_index)
{
    FHoge *item;

    item = FList_First(&(self->fList));
    while (in_index-- > 0) {
        item = FList_Next(&(self->fList), item);
        if (item == sii_nil) {
            break;
        }
    }
    return item;
}

static void
test_list_stack(void)
{
    FListStack stack;
    FHoge *hoge;

    FListStack_Initialize(&stack);

    /* push '0a' */
    hoge = FListStackHoge_Alloc(&stack);
    hoge->fDummy0 = 0;
    hoge->fDummy1[0] = 'a';
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 1) == sii_nil);

    /* push '1b' */
    hoge = FListStackHoge_Alloc(&stack);
    hoge->fDummy0 = 1;
    hoge->fDummy1[0] = 'b';
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 2) == sii_nil);

    /* push '2c' */
    hoge = FListStackHoge_Alloc(&stack);
    hoge->fDummy0 = 2;
    hoge->fDummy1[0] = 'c';
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 3) == sii_nil);

    /* push '3d' */
    hoge = FListStackHoge_Alloc(&stack);
    hoge->fDummy0 = 3;
    hoge->fDummy1[0] = 'd';
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 4) == sii_nil);

    /* push '4e' */
    hoge = FListStackHoge_Alloc(&stack);
    hoge->fDummy0 = 4;
    hoge->fDummy1[0] = 'e';
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 5) == sii_nil);

    /* pop '4e' */
    FListStack_Dealloc(&stack);
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 4) == sii_nil);

    /* push '5f' */
    hoge = FListStackHoge_Alloc(&stack);
    hoge->fDummy0 = 5;
    hoge->fDummy1[0] = 'f';
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 5) == sii_nil);

    /* pop '5f' */
    FListStack_Dealloc(&stack);
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 4) == sii_nil);

    /* pop '3d' */
    FListStack_Dealloc(&stack);
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 3) == sii_nil);

    /* pop '2c' */
    FListStack_Dealloc(&stack);
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListStackHoge_InquireX(&stack, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 2) == sii_nil);

    /* pop '1b' */
    FListStack_Dealloc(&stack);
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListStackHoge_InquireX(&stack, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 1) == sii_nil);

    /* pop '0a' */
    FListStack_Dealloc(&stack);
    hoge = FListStack_Inquire(&stack);
    SII_UT_ASSERT(hoge == sii_nil);
    SII_UT_ASSERT(FListStackHoge_InquireX(&stack, 0) == sii_nil);

    FListStack_Finalize(&stack);
}

static void
test_list_queue(void)
{
    FListQueue queue;
    FHoge *hoge;

    FListQueue_Initialize(&queue);

    /* enqueue '0a' */
    hoge = FListQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 0;
    hoge->fDummy1[0] = 'a';
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 1) == sii_nil);

    /* enqueue '1b' */
    hoge = FListQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 1;
    hoge->fDummy1[0] = 'b';
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 2) == sii_nil);

    /* enqueue '2c' */
    hoge = FListQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 2;
    hoge->fDummy1[0] = 'c';
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 3) == sii_nil);

    /* enqueue '3d' */
    hoge = FListQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 3;
    hoge->fDummy1[0] = 'd';
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 4) == sii_nil);

    /* enqueue '4e' */
    hoge = FListQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 4;
    hoge->fDummy1[0] = 'e';
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListQueueHoge_InquireX(&queue, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 5) == sii_nil);

    /* dequeue '0a' */
    FListQueue_Dealloc(&queue);
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 4) == sii_nil);

    /* enqueue '5f' */
    hoge = FListQueueHoge_Alloc(&queue);
    hoge->fDummy0 = 5;
    hoge->fDummy1[0] = 'f';
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FListQueueHoge_InquireX(&queue, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 5) == sii_nil);

    /* dequeue '1b' */
    FListQueue_Dealloc(&queue);
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FListQueueHoge_InquireX(&queue, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 4) == sii_nil);

    /* dequeue '2c' */
    FListQueue_Dealloc(&queue);
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FListQueueHoge_InquireX(&queue, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 3) == sii_nil);

    /* dequeue '3d' */
    FListQueue_Dealloc(&queue);
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    hoge = FListQueueHoge_InquireX(&queue, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 2) == sii_nil);

    /* dequeue '4e' */
    FListQueue_Dealloc(&queue);
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    hoge = FListQueueHoge_InquireX(&queue, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 5 && hoge->fDummy1[0] == 'f');
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 1) == sii_nil);

    /* dequeue '5f' */
    FListQueue_Dealloc(&queue);
    hoge = FListQueue_Inquire(&queue);
    SII_UT_ASSERT(hoge == sii_nil);
    SII_UT_ASSERT(FListQueueHoge_InquireX(&queue, 0) == sii_nil);

    FListQueue_Finalize(&queue);
}

static void
test_list_array(void)
{
    FListArray array;
    FHoge *hoge;

    FListArray_Initialize(&array);

    /* append '0a' */
    hoge = FListArrayHoge_Alloc(&array);
    hoge->fDummy0 = 0;
    hoge->fDummy1[0] = 'a';
    hoge = FListArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    SII_UT_ASSERT(FListArrayHoge_InquireX(&array, 1) == sii_nil);

    /* append '1b' */
    hoge = FListArrayHoge_Alloc(&array);
    hoge->fDummy0 = 1;
    hoge->fDummy1[0] = 'b';
    hoge = FListArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    SII_UT_ASSERT(FListArrayHoge_InquireX(&array, 2) == sii_nil);

    /* append '2c' */
    hoge = FListArrayHoge_Alloc(&array);
    hoge->fDummy0 = 2;
    hoge->fDummy1[0] = 'c';
    hoge = FListArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListArrayHoge_InquireX(&array, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    SII_UT_ASSERT(FListArrayHoge_InquireX(&array, 3) == sii_nil);

    /* append '3d' */
    hoge = FListArrayHoge_Alloc(&array);
    hoge->fDummy0 = 3;
    hoge->fDummy1[0] = 'd';
    hoge = FListArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListArrayHoge_InquireX(&array, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListArrayHoge_InquireX(&array, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    SII_UT_ASSERT(FListArrayHoge_InquireX(&array, 4) == sii_nil);

    /* append '4e' */
    hoge = FListArrayHoge_Alloc(&array);
    hoge->fDummy0 = 4;
    hoge->fDummy1[0] = 'e';
    hoge = FListArrayHoge_InquireX(&array, 0);
    SII_UT_ASSERT(hoge->fDummy0 == 0 && hoge->fDummy1[0] == 'a');
    hoge = FListArrayHoge_InquireX(&array, 1);
    SII_UT_ASSERT(hoge->fDummy0 == 1 && hoge->fDummy1[0] == 'b');
    hoge = FListArrayHoge_InquireX(&array, 2);
    SII_UT_ASSERT(hoge->fDummy0 == 2 && hoge->fDummy1[0] == 'c');
    hoge = FListArrayHoge_InquireX(&array, 3);
    SII_UT_ASSERT(hoge->fDummy0 == 3 && hoge->fDummy1[0] == 'd');
    hoge = FListArrayHoge_InquireX(&array, 4);
    SII_UT_ASSERT(hoge->fDummy0 == 4 && hoge->fDummy1[0] == 'e');
    SII_UT_ASSERT(FListArrayHoge_InquireX(&array, 5) == sii_nil);

    FListArray_Finalize(&array);
}

#endif /* USE_COLL_LIST */

/*=========================================================================*/

#ifdef MEASURING_TIME

#define STACK_OUTER_LOOP 1000    /* 1000 */
#define STACK_INNER_LOOP 1000    /* 1000 */
#define QUEUE_OUTER_LOOP 1000    /* 1000 */
#define QUEUE_INNER_LOOP 1000    /* 1000 */
#define ARRAY_OUTER_LOOP 1000    /* 1000 */
#define ARRAY_INNER_LOOP 1000    /* 1000 */

#include <stdio.h>
#include <time.h>

static sii_int
get_msec(void)
{
    return (clock()/(CLOCKS_PER_SEC/1000));
}

static void
test_tiny_stack_bench(void)
{
    FTinyStackHoge stack;
    FHoge *hoge;
    sii_int i, j, msec;

    FTinyStack_Initialize(&stack);

    msec = get_msec();
    for (i = 0; i < STACK_OUTER_LOOP; i++) {
        for (j = 0; j < STACK_INNER_LOOP; j++) {
            hoge = FTinyStackHoge_Alloc(&stack);
        }
        while (FTinyStack_Inquire(&stack)) {
            FTinyStackHoge_Dealloc(&stack);
        }
    }
    msec = get_msec() - msec; printf("Tiny stack %d msec.\n", msec);

    /* FTinyStack_Finalize(&stack); */ /* unnecessary */
}

static void
test_tiny_queue_bench(void)
{
    FTinyQueueHoge queue;
    FHoge *hoge;
    sii_int i, j, msec;

    FTinyQueue_Initialize(&queue);

    msec = get_msec();
    for (i = 0; i < QUEUE_OUTER_LOOP; i++) {
        for (j = 0; j < QUEUE_INNER_LOOP; j++) {
            hoge = FTinyQueueHoge_Alloc(&queue);
        }
        while (FTinyQueue_Inquire(&queue)) {
            FTinyQueueHoge_Dealloc(&queue);
        }
    }
    msec = get_msec() - msec; printf("Tiny queue %d msec.\n", msec);

    /* FTinyQueue_Finalize(&queue); */ /* unnecessary */
}

static void
test_tiny_array_bench(void)
{
    FTinyArrayHoge array;
    FHoge *hoge;
    sii_int i, j, msec;

    msec = get_msec();
    for (i = 0; i < ARRAY_OUTER_LOOP; i++) {
        FTinyArray_Initialize(&array);
        for (j = 0; j < ARRAY_INNER_LOOP; j++) {
            hoge = FTinyArrayHoge_Alloc(&array);
        }
        FTinyArray_Finalize(&array);
    }
    msec = get_msec() - msec; printf("Tiny array %d msec.\n", msec);

}

#ifdef USE_COLL_LIST

static void
test_list_stack_bench(void)
{
    FListStack stack;
    FHoge *hoge;
    sii_int i, j, msec;

    FListStack_Initialize(&stack);

    msec = get_msec();
    for (i = 0; i < STACK_OUTER_LOOP; i++) {
        for (j = 0; j < STACK_INNER_LOOP; j++) {
            hoge = FListStackHoge_Alloc(&stack);
        }
        while (FListStack_Inquire(&stack)) {
            FListStack_Dealloc(&stack);
        }
    }
    msec = get_msec() - msec; printf("List stack %d msec.\n", msec);

    FListStack_Finalize(&stack);
}

static void
test_list_queue_bench(void)
{
    FListQueue queue;
    FHoge *hoge;
    sii_int i, j, msec;

    FListQueue_Initialize(&queue);

    msec = get_msec();
    for (i = 0; i < QUEUE_OUTER_LOOP; i++) {
        for (j = 0; j < QUEUE_INNER_LOOP; j++) {
            hoge = FListQueueHoge_Alloc(&queue);
        }
        while (FListQueue_Inquire(&queue)) {
            FListQueue_Dealloc(&queue);
        }
    }
    msec = get_msec() - msec; printf("List queue %d msec.\n", msec);

    FListQueue_Finalize(&queue);
}

static void
test_list_array_bench(void)
{
    FListArray array;
    FHoge *hoge;
    sii_int i, j, msec;

    msec = get_msec();
    for (i = 0; i < ARRAY_OUTER_LOOP; i++) {
        FListArray_Initialize(&array);
        for (j = 0; j < ARRAY_INNER_LOOP; j++) {
            hoge = FListArrayHoge_Alloc(&array);
        }
        FListArray_Finalize(&array);
    }
    msec = get_msec() - msec; printf("List array %d msec.\n", msec);

}

#endif /* USE_COLL_LIST */

#endif /* MEASURING_TIME */

/*=========================================================================*/

SII_UT_TESTCASE(sii_nil) void
test_tiny_coll(utFTestFixture *in_fixture)
{
    test_tiny_stack();
    test_tiny_queue();
    test_tiny_array();

#ifdef USE_COLL_LIST
    test_list_stack();
    test_list_queue();
    test_list_array();
#endif

#ifdef MEASURING_TIME

    printf("PAGE_SIZE = %d, sizeof(FHoge) = %d\n", PAGE_SIZE, sii_sizeof(FHoge));
    printf("STACK_OUTER_LOOP = %d, STACK_INNNER_LOOP = %d\n", STACK_OUTER_LOOP, STACK_INNER_LOOP);
    printf("QUEUE_OUTER_LOOP = %d, QUEUE_INNNER_LOOP = %d\n", QUEUE_OUTER_LOOP, QUEUE_INNER_LOOP);
    printf("ARRAY_OUTER_LOOP = %d, ARRAY_INNNER_LOOP = %d\n", ARRAY_OUTER_LOOP, ARRAY_INNER_LOOP);
    test_tiny_stack_bench();
    test_tiny_queue_bench();
    test_tiny_array_bench();

#ifdef USE_COLL_LIST
    test_list_stack_bench();
    test_list_queue_bench();
    test_list_array_bench();
#endif

#endif
}
