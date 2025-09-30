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

testClassName = project_name.upper() + 'GetValue'

template_file = open('%s/%s/%s_template.py' %(driver_root, project_name, project_name))
f             = open('%s/%s/%s_get_value_test.py' %(driver_root, project_name, project_name), 'w')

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
            testMethodName = '''test_nominal_GetVal_%s''' %(param_name.replace('.','_'))
            f.write((method_indent_number - 2)*' ' + "methods['%s'] = {'pan_params':['%s']}\n" %(testMethodName.replace('%',''),param_name))
    
for param_dic in PARAMS:
    param_name = param_dic['name']
    testMethodName = '''test_nominal_GetVal_%s''' %(param_name.replace('.','_'))
    f.write((method_indent_number - 2)*' ' + 'def %s(self):\n' %(testMethodName.replace('%',''))) #ignore the space between the keyword 'def' and the function name
    f.write((method_indent_number + 5)*' ' + 'current_method = inspect.stack()[0][3]\n')
    f.write((method_indent_number + 5)*' ' + 'thisMethod = getattr(self, current_method)\n')
          
    f.write((method_indent_number + 5)*' ' + 'shouldPass = self.configureStubs(thisMethod, current_method)\n')
    f.write((method_indent_number + 5)*' ' + "test_logger.debug('Test should pass: %s' %(str(shouldPass)))\n")
    f.write((method_indent_number + 5)*' ' + 'self._startToInform(False)\n')
    f.write((method_indent_number + 5)*' ' + 'try:\n')
    
    f.write((method_indent_number + 6)*' ' + "status = self.cpe.GetParameterValues(['%s'])\n" %(param_name.replace('%u','1')))
    f.write((method_indent_number + 6)*' ' + 'test_logger.debug(status)\n')
    f.write((method_indent_number + 6)*' ' + 'self.assertTrue(shouldPass)\n')
           
    f.write((method_indent_number + 5)*' ' + 'except Exception, e:\n')
    f.write((method_indent_number + 6)*' ' + 'test_logger.debug(e)\n')
    f.write((method_indent_number + 6)*' ' + 'self.assertFalse(shouldPass)\n')
    
    f.write('\n\n')
    
    
