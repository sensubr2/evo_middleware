 /*
   Copyright (c) NDS Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "dcf.h"

static struct DCF_ENUM_VALUE_DATA rows1[] = {
	{PAN_ENUM_NULL, PAN_PARAM_NULL, ""},
};

struct DCF_ENUM_VALUE_DATA_TABLE dcfEnumValueDataTable={
	.rows=rows1,
	.numRows=1,
};

static struct DCF_PARAM_2_ENUM_DATA rows2[] = {
	{PAN_PARAM_NULL , PAN_ENUM_NULL},
};
struct DCF_PARAM_2_ENUM_DATA_TABLE dcfParam2EnumTable={
	.rows = rows2,
	.numRows=1,
};

