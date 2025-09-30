/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <glib.h>
#include <sii/unittest.h>
#include <sii/jsexec.h>
#include <sii/global.h>

static GMainLoop *loop;

static void
test_0001_terminator(sii_opaque in_userdata)
{
    g_main_loop_quit(loop);
}

SII_UT_TESTCASE(sii_nil) void
test_0001(utFTestFixture *in_fixture)
{
    jsFUniverse *jsuniv;
    jsFGlobal jsglobal;
    jsFHost jshost;
    jsFCodeFragment *jscode;
    jsFProcess *jsproc;
    FString *s;
    FPeerTimer timer;

    sii_package_all_initialize();

    loop = g_main_loop_new(NULL, TRUE);
    FPeerTimer_SetTimer(1000, test_0001_terminator, 0, &timer);

    jsuniv = jsFUniverse_Universe();
    jsFGlobal_Initialize(&jsglobal, jsuniv);
    jsFHost_Initialize(&jshost, &jsglobal);
    jscode = jsFCodeFragment_New(&jshost);
    s = FString_NewSSA(SII_T("1 + 1"), 5);
    jsFCodeFragment_AppendText(jscode, s);
    jsFCodeFragment_Start(jscode);
    jsproc = jsFProcess_New(&jshost, jscode);
    jsFProcess_Start(jsproc);

    g_main_loop_run(loop);
    g_main_loop_unref(loop);

    jsFProcess_Delete(jsproc);
    jsFCodeFragment_Delete(jscode);
    jsFHost_Finalize(&jshost);
    jsFGlobal_Finalize(&jsglobal);

    sii_package_all_finalize();
}

