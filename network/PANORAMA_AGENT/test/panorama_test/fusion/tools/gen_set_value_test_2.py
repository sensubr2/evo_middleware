import sys, os
import re

from stubs.default_values import *
from stubs_list import  *

module_to_load = sys.argv[1]
driver_root = sys.argv[2]

module = __import__(module_to_load , globals(),locals(), ['PARAMS'])
PARAMS = getattr(module, 'PARAMS')
IGNORED_PARAMS = ['Device.DeviceInfo.X_NDS_COM_LastSWDLTime', 'Device.DeviceInfo.X_NDS_COM_LastSWDLStatus']

#full list of parameters for the current project

#imported module will start by project_; for UPC, upc_params; here upc.upc_params
project_name = (module.__name__).split('.')[0]

#search the directory for the project test directory, it should be one level
#above the current directory
if not os.path.exists(driver_root + '/' + project_name):
    raise Exception('Cannot find the project directory')

testClassName = project_name.upper() + 'SetValue'

template_file = open('%s/%s/%s_template.py' %(driver_root, project_name, project_name))
f             = open('%s/%s/%s_set_value_test.py' %(driver_root, project_name, project_name), 'w')

#Finding indentation step for a method:
for line in template_file:
    if re.search('def __init__', line):
        method_indent_number = line.count(' ')

#restart the file
template_file.seek(0)

for line in template_file:
    line = line.replace('__TESTCLASSNAME__', testClassName)
    f.write(line)
    #Need to write the dictionary of parameter before anything else
    #There is better to do so but it won't bring anything so do it the easy way
    if re.search('class ' + testClassName, line):
        f.write('\n\n')
        f.write((method_indent_number - 2)*' ' + 'methods = {}\n')
        for param_dic in PARAMS:
            param_name = param_dic['name']
            if param_name not in IGNORED_PARAMS:
                testMethodName = '''test_nominal_SetVal_%s''' %(param_name.replace('.','_'))
                f.write((method_indent_number - 2)*' ' + "methods['%s'] = {'pan_params':['%s']}\n" %(testMethodName.replace('%',''),param_name))

def write_test(param_name, value, stubs, valueToSet=None):
    if valueToSet is None:
        valueToSet=value
    testMethodName = '''test_n_SetVal_%s''' %(param_name.replace('.','_'))
    f.write((method_indent_number - 2)*' ' + 'def %s_%s(self):\n' %(testMethodName.replace('%',''),str(value).replace('-','').replace('+','').replace('.','').replace(':','').replace(' ',''))) #ignore the space between the keyword 'def' and the function name
    f.write((method_indent_number + 5)*' ' + 'current_method = inspect.stack()[0][3]\n')
    f.write((method_indent_number + 5)*' ' + 'thisMethod = getattr(self, current_method)\n')

    if stubs is not None:
        f.write((method_indent_number + 5)*' ' + 'beforeInValues={}\n')
        for stubName in stubs:
            inParams=[a["IN"] for a in STUBS if a['NAME']==stubName][0]
            for inParam in inParams:
                f.write((method_indent_number + 5)*' ' + 'beforeInValues["%s"]=active_pan_wrapper.proxy.get_stub_in_param("%s","%s")\n'%(inParam['NAME'],stubName,inParam['NAME']))


    f.write((method_indent_number + 5)*' ' + 'self._startToInform(False)\n')
    f.write((method_indent_number + 5)*' ' + 'try:\n')

    f.write((method_indent_number + 6)*' ' + "status = self.cpe.SetParameterValues([('%s','%s')])\n" %(param_name, valueToSet))
    if param_dic['info']['access'] != 'r' : #'rw'
        f.write((method_indent_number + 6)*' ' + "self.assertEqual(status, '0')\n")

    f.write((method_indent_number + 5)*' ' + 'except Exception, e:\n')
    if param_dic['info']['access'] == 'r' :
        f.write((method_indent_number + 6)*' ' + "#Read only param, should get an exception\n")
        f.write((method_indent_number + 6)*' ' + 'test_logger.debug(e.resp)\n')
        f.write((method_indent_number + 6)*' ' + "self.assertEqual('1', '1')\n")
    else:
        f.write((method_indent_number + 6)*' ' + 'test_logger.debug(e.resp)\n')
        f.write((method_indent_number + 6)*' ' + "self.assertEqual('0', '1')\n")
    f.write((method_indent_number + 5)*' ' + 'finally:\n')
    f.write((method_indent_number + 6)*' ' + 'pass\n')

    if stubs is not None:
        f.write((method_indent_number + 5)*' ' + 'afterInValues={}\n')
        for stubName in stubs:
            inParams=[a["IN"] for a in STUBS if a['NAME']==stubName][0]
            for inParam in inParams:
                f.write((method_indent_number + 5)*' ' + 'afterInValues["%s"]=active_pan_wrapper.proxy.get_stub_in_param("%s","%s")\n'%(inParam['NAME'],stubName,inParam['NAME']))
        f.write((method_indent_number + 5)*' ' + 'self.assertNotEqual(afterInValues,beforeInValues)\n')

    f.write('\n\n')



for param_dic in PARAMS:
    param_name = param_dic['name']
    if param_name not in IGNORED_PARAMS:
		if param_dic['info'].has_key('values'):
			for value in param_dic['info']['values']:
				if str(value).lower()!='undef':
					write_test(param_name, value, None)
		else:
			write_test(param_name, DEFAULT_VAL_STRING, None)


