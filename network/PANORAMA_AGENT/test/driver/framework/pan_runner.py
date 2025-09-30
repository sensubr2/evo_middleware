#!/usr/local/bin/python
__unittest = True


import sys
import tuples
from unittest2.main import TestProgram, USAGE_AS_MAIN
from unittest2 import loader
from types import FunctionType, CodeType

def counter_str(counter):
    ret='-'
    for c in counter:
        ret = ret + str(c) + '-'
    return ret

class PanTestProgram(TestProgram):

    def _unwind_test_object(self, test_object):
        outer_iterator = iter(test_object)
        outer_test = None
        while True:
            try:
                #replace the original list of tests by the generated one
                #it might be that some test methods are expanded (since they depend on stubs)
                #and other not (since they do not depend on stubs -do not contain the word nominal-)
                #in this case, move the latters to the generated list in order not to discard it
                if outer_test:
                    if hasattr(outer_test, 'generated_test_list'):
                        for i in  outer_test.to_remove_list:
                           outer_test._tests[i] = None
                        outer_test._tests = filter(None, outer_test._tests)
                        outer_test._tests.extend(outer_test.generated_test_list)
                        outer_test.generated_test_list = None
                outer_test = outer_iterator.next()
                if hasattr(outer_test, '_wrapped_run'):
                    self.__dict__['motherTestObject'] = outer_test
                    self._unwind_test_object(outer_test)
                else:
                    if True:
                            test = outer_test
                            tokens = test._testMethodName.split('_')
                            #if we don't find the word 'nominal', it means there is no dependencies on stubs, skip it
                            #and let it run without change
                            if len(tokens) < 2:
                                return 
                            if tokens[1] != 'nominal':
                                return
                            
                            #getting the test object that contain the current test method
                            motherTestObject = self.__dict__['motherTestObject']
                            #Getting the nominal method for the current test
                            nominalMethod = getattr(test.__class__, test._testMethodName)
                            #Making the new method from nomimal method code
                            testAdded = 0
                            try:
                                # get one by one all the possible values of the "out" parameters (including return parameter) 
                                # for the stubs under the form of a dictionary of dictionaries, for instance:
                                #
                                #    {
                                #     'PDM_FS_GetPrimaryDevice':
                                #        {'STUB': 'PDM_FS_GetPrimaryDevice',
                                #        'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 314712066}, 
                                #                   {'PRIORITY': 1, 'PARAM_NAME': 'devHandle', 'TYPE': 'PDM_DEVICES_DeviceType', 'VALUE': [1]}], 
                                #                    'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.HardDisk.%u.ModelNumber'},
                                #     'SPM_API_Disk_GetProperty': 
                                #         {'STUB': 'SPM_API_Disk_GetProperty', 
                                #        'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 230817794},
                                #                   {'PRIORITY': 1, 'PARAM_NAME': 'value', 'TYPE': 'uint32_t', 'VALUE': [555]}], 
                                #                    'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.HardDisk.%u.Temperature'},
                                #     'PDM_DEVICES_GetModelString': 
                                #       {'STUB': 'PDM_DEVICES_GetModelString',
                                #        'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 314712066},
                                #                   {'PRIORITY': 2, 'PARAM_NAME': 'model', 'TYPE': 'STRING', 'VALUE': ['ANY']}],
                                #                   'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.HardDisk.%u.ModelNumber'}
                                #    }
                                try:
                                    if test.__class__.methods[nominalMethod.func_name].has_key('pan_params') and test.__class__.methods[nominalMethod.func_name].has_key('stubs'):
                                        raise Exception('For a given test, specify either the list of TR069 it depends or the list of stubs, not both')
                                
                                    input_list = []
                                    if test.__class__.methods[nominalMethod.func_name].has_key('pan_params'):
                                        input_list = test.__class__.methods[nominalMethod.func_name]['pan_params']
                                        list_type = 'PARAMS'
                                    if test.__class__.methods[nominalMethod.func_name].has_key('stubs'):
                                        input_list = test.__class__.methods[nominalMethod.func_name]['stubs']
                                        list_type = 'STUBS'
                                    if not input_list:
                                        raise Exception('A nominal test method must have a non empty entry in the method dictionary of the parent class')
                                except AttributeError:
                                    raise Exception("The parent class of a nominal test method must have a 'methods' dictionary")
                                                                                                                                                         
                                for stub_dic, counter, cardinal_list in tuples.generate_tuple(self.stubs + '.stubs_list',
                                                                                              self.project + '.%s_params' %(self.project),
                                                                                              input_list,
                                                                                              list_type):

                                    #return the sum of all the priorities
                                    totalPriority = 0
                                    for param_set in [d['PARAMS'] for d in stub_dic.values()]:
                                        totalPriority += sum(map(lambda x: x['PRIORITY'], param_set))
                                        #If the total priority is the length of the counter, then it means every parameter has
                                        #priority 1 which the 'PASS' case
                                    
                                    if totalPriority == len(counter):
                                        replace_value = 'level_1'
                                    else :
                                        replace_value = 'other_level'
                                       
                                    newMethodName = '%s_%s' %(nominalMethod.func_name,counter_str(counter))
                                    newMethodName = newMethodName.replace('nominal', replace_value)
                                        
                                    #Cannot use directly the code from the nominal function since the name of the code object
                                    # (i.e. the function name) is read-only. We need to have the function name matching the generated
                                    #function.
                                    co = nominalMethod.func_code
                                    code_object = CodeType(co.co_argcount,
                                                           co.co_nlocals,
                                                           co.co_stacksize,
                                                           co.co_flags,
                                                           co.co_code,
                                                           co.co_consts,
                                                           co.co_names,
                                                           co.co_varnames,
                                                           co.co_filename,
                                                           newMethodName, #change the name in the code
                                                           co.co_firstlineno,
                                                           co.co_lnotab)
        
                                    func = FunctionType(code_object,
                                                        globals = nominalMethod.func_globals,
                                                        closure = nominalMethod.func_closure,
                                                        name = newMethodName)
                                        
                                    func.func_name = newMethodName
                               
                                    #Assigning to the dictionary of the newly created test function the parameter values
                                    #for the stubs. This dictionary will be used at run time by the test function to configure each stubs 
                                    func.func_dict['stubs_values'] = stub_dic
                                    #adding the new method to the test class
                                    setattr(test.__class__, newMethodName, func)
                                    #creating a new test object from the updated class
                                    new_instance = test.__class__(newMethodName)
                                    #list where the generated tests will be stored
                                    if not hasattr(motherTestObject, 'generated_test_list'):
                                        motherTestObject.generated_test_list = []
                                        motherTestObject.to_remove_list = []
                                    motherTestObject.generated_test_list.append(new_instance)
                                    theCurrentIndex = motherTestObject._tests.index(test)
                                    if theCurrentIndex not in motherTestObject.to_remove_list:
                                        motherTestObject.to_remove_list.append(theCurrentIndex)
                                    testAdded += 1
                                    
                            except KeyError:
                                #if a test method as the keyword 'nominal' but depends on no parameter
                                #Silently catch the exception
                                pass
                               
            except StopIteration:
                break
    
    def runTests(self):
        self.exit=False
        super(PanTestProgram, self).runTests()
        if self.result.wasSuccessful():
            print("Run Summary: (Total: %d, Run: %d, Passed: %d, Failed: %d, Skipped: %d)" % (self.result.testsRun+len(self.result.skipped),
                                                                                              self.result.testsRun, 
                                                                                              self.result.testsRun, 
                                                                                              len(self.result.failures), 
                                                                                              len(self.result.skipped)))
        else:
            print("Run Summary: (Total: %d, Run: %d, Passed: %d, Failed: %d, Skipped: %d)" % (self.result.testsRun+len(self.result.skipped),
                                                                                              self.result.testsRun, 
                                                                                              self.result.testsRun-1, 
                                                                                              1,
                                                                                              len(self.result.skipped)))
        sys.exit(not self.result.wasSuccessful())

    def parseArgs(self, argv):
        from optparse import OptionParser
        #We added the option --project and --stubs to leave a chance to override the default (stubs = fusion, project = upc)
        #then we remove these options from argv that are not known to unit2 and pass control to it        
        parser = OptionParser()
        parser.add_option("-u", "--stubs", action="store", dest="stubs", default="fusion", help="Middleware for which we load stubs")
        parser.add_option("-j", "--project", action="store", dest="project",default="upc", help="Project name, e.g. upc")
        parser.add_option('-v', '--verbose', dest='verbose', default=False, help='Verbose output', action='store_true')
        parser.add_option('-f', '--failfast', dest='failfast', default=False, help='Stop on first fail or error',action='store_true')
        parser.add_option('-c', '--catch', dest='catchbreak', default=False, help='Catch ctrl-C and display results so far', action='store_true')
        parser.add_option('-b', '--buffer', dest='buffer', default=False, help='Buffer stdout and stderr during tests', action='store_true')
        parser.add_option('-s', '--start-directory', dest='start', default='.', help="Directory to start discovery ('.' default)")
        parser.add_option('-p', '--pattern', dest='pattern', default='test*.py',help="Pattern to match tests ('test*.py' default)")
        parser.add_option('-t', '--top-level-directory', dest='top', default=None, help='Top level directory of project (defaults to start directory)')

        (o, args) = parser.parse_args(argv[1:])
        #store the stubs and the project, will be passe to the module 'tuples'
        self.stubs = o.stubs
        self.project = o.project

        #remove options not known to unit2
        extra_opts = ['-j','--project','-u', '--stubs']
        l = argv
        for w in l:
            if w in extra_opts:
                where = l.index(w)
                l[where] = None
                l[where + 1] = None
        argv = filter(None, argv)

        super(PanTestProgram, self).parseArgs(argv)
        self._unwind_test_object(self.test._tests)
        
main = PanTestProgram

if __name__ == '__main__':
    PanTestProgram.USAGE = USAGE_AS_MAIN
    main()
        

        



