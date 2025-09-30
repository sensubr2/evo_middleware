#! python

import fileinput
import re
from sys import stdout

#gen_file=open('mha_dcf_table.c','w')
gen_file=stdout

gen_file.write('''
/* FILE GENERATED FROM pan_params.h */

#include "pan_params.h"
#include "kdg_dcf_cfg.h"
#include "dcf.h"
#define MAKE_PARAM_METADATA(a, b, c) {a, #a, b, c}

static struct PAN_PARAM_METADATA panParamMetadata[] = {
''')

for line in fileinput.input():
	TYPES={'S':'string','B':'boolean','U':'uint32','I':'int32','D':'dateTime','H':'hexbinary','E':'panEnum'}
	m = re.search("^#define (VIRTUAL_PARAM_)([UIBSDHE])(\w+)", line)
	if m is not None:
		param_name=''
		for i in range(1,4):
			param_name=param_name+m.group(i)
		gen_file.write('MAKE_PARAM_METADATA(%(param_name)- 60sPAN_DATATYPE_%(pan_type)s, %(i_count)d),\n' \
			% { 'param_name':param_name+",", 'pan_type':TYPES[m.group(2)], 'i_count':len(re.findall('_i_', param_name))})
	m = re.search("^#define (PAN_PARAM_)([UIBSDHE])(\w+)", line)
	if m is not None:
		param_name=''
		for i in range(1,4):
			param_name=param_name+m.group(i)
		gen_file.write('MAKE_PARAM_METADATA(%(param_name)- 60sPAN_DATATYPE_%(pan_type)s, %(i_count)d),\n' \
			% { 'param_name':param_name+",", 'pan_type':TYPES[m.group(2)], 'i_count':len(re.findall('_i_', param_name))})
	
	
	
gen_file.write('''
};

struct PAN_PARAM_METADATA_TABLE g_panParamMetadataTable = {
	.rows = panParamMetadata,
	.numRows = sizeof(panParamMetadata)/sizeof(panParamMetadata[0])
};

''')
#gen_file.close()
