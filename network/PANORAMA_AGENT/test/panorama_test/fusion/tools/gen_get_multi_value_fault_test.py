import sys, os
import re

from stubs.default_values import * 

#module containing all parameters details
module_to_load = sys.argv[1]
driver_root = sys.argv[2]

module = __import__(module_to_load , globals(),locals(), ['PARAMS'])
PARAMS = getattr(module, 'PARAMS')

#full list of parameters for the current project

#imported module will start by project_; for UPC, upc_params; here upc.upc_params
project_name = (module.__name__).split('.')[0]

#search the directory for the project test directory, it should be one level
#above the current directory
if not os.path.exists(driver_root + '/' + project_name):
    raise Exception('Cannot find the project directory')

testClassName = project_name.upper() + 'GetMultiValFault'

template_file = open('%s/%s/%s_template.py' %(driver_root, project_name, project_name))
f             = open('%s/%s/%s_get_multival_fault_test.py' %(driver_root, project_name, project_name), 'w')

#Finding indentation step for a method:
for line in template_file:
    if re.search('def __init__', line):
        method_indent_number = line.count(' ')

#restart the file
template_file.seek(0)

for line in template_file:
    line = line.replace('__TESTCLASSNAME__', testClassName)
    f.write(line)
    
for param_dic in PARAMS:
    param_name = param_dic['name']
    if param_name.find('%u') != -1 :
        testMethodName = '''test_GetMultiValFault_%s''' %(param_name.replace('.','_'))
        f.write((method_indent_number - 2)*' ' + 'def %s(self):\n' %(testMethodName.replace('%',''))) #ignore the space between the keyword 'def' and the function name
        f.write((method_indent_number + 5)*' ' + 'self._startToInform(False)\n')
        f.write((method_indent_number + 5)*' ' + 'try:\n')
        f.write((method_indent_number + 6)*' ' + "status = self.cpe.GetParameterValues(['%s'])\n" %(param_name.replace('%u','3')))
        f.write((method_indent_number + 6)*' ' + 'test_logger.debug(status)\n')
        f.write((method_indent_number + 6)*' ' + 'self.assertTrue(False)\n')
        f.write((method_indent_number + 5)*' ' + 'except Exception, e:\n')
        f.write((method_indent_number + 6)*' ' + 'test_logger.debug(e)\n')
        f.write((method_indent_number + 6)*' ' + 'self.assertTrue(True)\n')
        f.write('\n\n')
    
    
