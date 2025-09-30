/* -*- mode: c; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/coll.h>
#include <sii/memory.h>

sii_bool
FPagedMemory_Initialize(FPagedMemory *in_obj)
{
    in_obj->fFirstPage = sii_nil;
    return sii_true;
}

void *
FPagedMemory_NewPage(FPagedMemory *self, sii_int in_pages)
{
    FPagedMemoryPage *page;

    SII_ASSERT(in_pages > 0);

    page = sii_mempage_alloc(in_pages);
    if (!page)
        return sii_nil;
    page->fPages = in_pages;
    if (self->fFirstPage) {
        page->fPrevPage = self->fFirstPage->fPrevPage;
        page->fNextPage = self->fFirstPage;
        self->fFirstPage->fPrevPage->fNextPage = page;
        self->fFirstPage->fPrevPage = page;
    } else {
        page->fPrevPage = page;
        page->fNextPage = page;
        self->fFirstPage = page;
    }
    return page;
}

void *
FPagedMemory_ResizePage(FPagedMemory *self, void *in_cur_page, sii_int in_new_pages)
{
    FPagedMemoryPage *cur_page, *new_page;

    SII_ASSERT(in_cur_page);
    SII_ASSERT(in_new_pages > 0);

    cur_page = in_cur_page;
    new_page = sii_mempage_realloc(cur_page, in_new_pages);
    if (!new_page)
        return sii_nil;
    new_page->fPages = in_new_pages;
    if (new_page != cur_page) {
        if (new_page->fNextPage == cur_page) {
            SII_ASSERT(new_page->fPrevPage == cur_page && self->fFirstPage == cur_page);
            new_page->fPrevPage = new_page;
            new_page->fNextPage = new_page;
            self->fFirstPage = new_page;
        } else {
            if (self->fFirstPage == cur_page)
                self->fFirstPage = new_page;
            new_page->fPrevPage->fNextPage = new_page;
            new_page->fNextPage->fPrevPage = new_page;
        }
    }
    return new_page;
}

void
FPagedMemory_DeletePage(FPagedMemory *self, void *in_page)
{
    FPagedMemoryPage *page;

    SII_ASSERT(in_page);

    page = in_page;
    if (page->fNextPage == page) {
        self->fFirstPage = sii_nil;
    } else {
        if (self->fFirstPage == page)
            self->fFirstPage = page->fNextPage;
        page->fPrevPage->fNextPage = page->fNextPage;
        page->fNextPage->fPrevPage = page->fPrevPage;
    }
    sii_mempage_free(page);
}

void
FPagedMemory_DeleteAllPages(FPagedMemory *self)
{
    FPagedMemoryPage *page;

    for (;;) {
        page = self->fFirstPage;
        if (!page)
            break;
        FPagedMemory_DeletePage(self, page);
    }
}

#ifdef SII_CONFIG_DEBUG

sii_int
sii_mempage_pagesize(sii_int in_pages)
{
    return sii_mempage_pagesize_(in_pages);
}

void *
sii_mempage_alloc(sii_int in_pages)
{
    return sii_mempage_alloc_(in_pages);
}

void *
sii_mempage_realloc(void *in_cur_page, sii_int in_new_pages)
{
    return sii_mempage_realloc_(in_cur_page, in_new_pages);
}

void
sii_mempage_free(void *in_page)
{
    sii_mempage_free_(in_page);
}

void *
FPagedMemory_FirstPage(FPagedMemory *self)
{
    return FPagedMemory_FirstPage_(self);
}

void *
FPagedMemory_PrevPage(FPagedMemory *self, void *in_page)
{
    return FPagedMemory_PrevPage_(self, in_page);
}

void *
FPagedMemory_NextPage(FPagedMemory *self, void *in_page)
{
    return FPagedMemory_NextPage_(self, in_page);
}

void *
FPagedMemory_PageTail(FPagedMemory *self, void *in_page)
{
    return FPagedMemory_PageTail_(self, in_page);
}

void
FPagedMemory_Finalize(FPagedMemory *self)
{
    FPagedMemory_Finalize_(self);
}

#endif
