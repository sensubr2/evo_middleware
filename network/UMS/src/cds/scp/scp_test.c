/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

/* This file is used in the test application which runs in isolation
 * from UMS code
 * */
#include <stdio.h>
#include "cds_scp.h"
#include "ums_scp_tree.h"

int main(int argc, char ** argv)
{
    struct UMS_SCP_Tree *pParseTree = NULL;
    if (argc > 1)
    {
        UMS_CDSS_SCP_Parse(argv[1], &pParseTree);
        UMS_CDSS_SCP_FreeParseTree(pParseTree);
    }
    return 0;
}
