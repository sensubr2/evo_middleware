#!/usr/local/bin/python

import re
import fileinput
from sys import argv

f=fileinput.input(argv[1])
id=1
for l in f:
	if re.match('''#define PAN_PARAM_[EUISBD]_''',l.strip()) is None:
		print l.strip()
	elif re.match('''.*PAN_GROUP_MASK''',l.strip()) is not None:
		print l.strip()
	else:
		'''Splitting the line into 4 parts: <#define> <PAN_PARAM> <ID> <COMMENTS etc.>'''
		splits = l.split(None, 3)
		etc=''
		try:
			etc = splits[3].strip()
		except:
			pass
		print '''#define %(param)-50s ((PAN_PARAM)%(id)uU) %(etc)s'''%{'param':splits[1],'id':id,'etc':etc}
		id = id + 1

