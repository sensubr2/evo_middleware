
#This is an iterator. Provide a tuple of values for each iteration that represent the
#	set of all the values for all the stubs on which the set of parameter (data_model_param_list)
#	is depending on.
		
#	Will output for each iteration something of the following form:
#	Counter: [2, 7, 1, 0, 2, 1]
#     {'PREFS_API_TERMINAL_GetPictureFormat':
#       {'STUB': 'PREFS_API_TERMINAL_GetPictureFormat', 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat', 
#           'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 113377283},
#                     {'PRIORITY': 7, 'PARAM_NAME': 'l_picture_format', 'TYPE': 'PREFS_API_TERMINAL_PictureFormat', 'VALUE': [128]}
#                   ]
#     },
#       'PREFS_API_Session_GetTerminal':
#        {'STUB': 'PREFS_API_Session_GetTerminal', 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat', 
#               'PARAMS': [{'PRIORITY': 2, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 113377281}, 
#                         {'PRIORITY': 1, 'PARAM_NAME': 'l_terminal_handle', 'TYPE': 'PREFS_API_TerminalHandle', 'VALUE': [555]}]
#     },
#     'PREFS_API_TERMINAL_GetPropUint32': 
#      {'STUB': 'PREFS_API_TERMINAL_GetPropUint32', 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.AVSettings.SCARTTVVideoFormat',
#        'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 113377283},
#                 {'PRIORITY': 2, 'PARAM_NAME': 'l_value', 'TYPE': 'uint32_t', 'VALUE': [2]}
#               ]
#      }
#    }

STUBS = []
PARAMS = []        

#to extract a param_spec or a stub spec
def get_item_spec(name, the_list_to_search):
    for item in the_list_to_search:
        try:
            if item['NAME'] == name:
                return item
        except:
            if item['name'] == name:
                return item

def get_stub_specs_from_input_list(input_list, list_type):
    '''Take a list of TR069 parameter names and produce the a list of stub specifications
       from the <project>_params.py and stubs_list.py modules '''

    stub_specs = []
    if 'PARAMS' == list_type:
        #getting the param_spec for each parameter in data_model_param_list
        param_spec_list = map(lambda x: get_item_spec(x, PARAMS), input_list)
        if not all(param_spec_list):
            print param_spec_list
            print input_list
            raise Exception('No parameter specifications found for %s, are parameter names correct?' %(str(dm_param_list)))
        for item in param_spec_list:
            if not item['info'].has_key('stubs'):
                continue
            #for each stub name, get the full stub specification from the stub module, i.e. something like:
            #{
             # "NAME":"PDM_FS_GetPrimaryDevice", 
             # "SIGNATURE": {"IN":"(SYSTEMCOMMON_DEVICE_HANDLE *devHandle)", "OUT":"SYSTEM_STATUS"},
             # "OUT" : [{"NAME":"devHandle", "TYPE":"PDM_DEVICES_DeviceType", "VALUES":[{"VAL":[1], "PRIORITY":1}], "SIZE":1}],
             # "RETURN":{"TYPE":"SYSTEM_STATUS", "VALUES":[{"VAL":PDM_FS_STATUS_OK, "PRIORITY":1},{"VAL":PDM_FS_STATUS_FAILURE, "PRIORITY":2},{"VAL":PDM_FS_STATUS_NOT_INITIALISED, "PRIORITY":3} ]}
            #}
            tmpList = map(lambda x: get_item_spec(x, STUBS), item['info']['stubs'])
            for s_spec in tmpList:
                #Add the name of the parameter depends on this stub spec; not used for now
            	s_spec['DATA_MODEL_PARAM'] =  item['name']
            stub_specs += tmpList 

    if 'STUBS' == list_type:
        stub_specs = map(lambda x: get_item_spec(x, STUBS), input_list)

    return stub_specs

def make_extended_stub_specs(stub_spec_list):
    '''From a list a stub specifications like this (a list of dictionaries) :
        {
          "NAME":"PREFS_API_TERMINAL_GetPictureFormat", 
          "SIGNATURE": {"IN":"(PREFS_API_TerminalHandle l_terminal_handle, PREFS_API_TERMINAL_OutputType l_output_type, PREFS_API_TERMINAL_PictureFormat *l_picture_format)", "OUT":"SYSTEM_STATUS"},
          "OUT" : [{"NAME":"l_picture_format", "TYPE":"PREFS_API_TERMINAL_PictureFormat", "VALUES":[{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3], "PRIORITY":1},{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9PBX], "PRIORITY":2},{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3L], "PRIORITY":3},{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9], "PRIORITY":3},{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3PS], "PRIORITY":4},{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3NC], "PRIORITY":5},{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9Z], "PRIORITY":6},{"VAL":[PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_14_9Z], "PRIORITY":7}], "SIZE":1}],
          "RETURN":{"TYPE":"SYSTEM_STATUS", "VALUES":[{"VAL":PREFS_API_STATUS_OK, "PRIORITY":1},{"VAL":PREFS_API_STATUS_FAILURE, "PRIORITY":2},{"VAL":PREFS_API_STATUS_INVALID_PARAM, "PRIORITY":3}]}
        },
        We make an "extended list" that "develops" the above version to obtain something like (with also the DATA_MODEL_PARAM field not used for now):
        { 
            'STUB' : 'PREFS_API_TERMINAL_GetPictureFormat',
            'NAME':'l_picture_format',
            'DATA_MODEL_PARAM':<p1>
            'TYPE':'PREFS_API_TERMINAL_PictureFormat'
            'VALUES':[([PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_4_3], 1), # the value and its priority
                    ([PREFS_API_TERMINAL_VALUE_PICTURE_FORMAT_16_9PBX], 2]
         },
         {
             'STUB':'PREFS_API_TERMINAL_GetPictureFormat',
             'NAME':'RETURN',
              'DATA_MODEL_PARAM':<p1>
             'TYPE':'SYSTEM_STATUS',
             'VALUES':[(PREFS_API_STATUS_OK, 1),
                       (PREFS_API_STATUS_FAILURE, 2),
                       (PREFS_API_STATUS_INVALID_PARAM, 3)]
         }
         We see that this representation is an extended version: for every "out" parameters (including return parameter), we create a dictionary with the same stub name, the only
         difference is the "out" parameter at hand along with its possible values.
         We also return a list that represents the cardinal for each parameter: if the example above, the parameter 'l_picture_format' can takes 2 values so the cardinal is 2
     '''
    
    extended_stubs_values_spec = []
    cardinal_list = []

    for stub_spec in stub_spec_list:
        aDic = {}
        if stub_spec.has_key('DATA_MODEL_PARAM'):
            aDic['DATA_MODEL_PARAM'] = stub_spec['DATA_MODEL_PARAM']
        #the name of the stub
        aDic['STUB'] = stub_spec['NAME']
        return_value_list = [(value_dic['VAL'],value_dic['PRIORITY']) for value_dic in stub_spec['RETURN']['VALUES']]
        #add the full range of value for the return parameter
        aDic['NAME'] = 'RETURN'
        aDic['VALUES'] = return_value_list
        aDic['TYPE'] = stub_spec['RETURN']['TYPE']

        extended_stubs_values_spec.append(aDic)
        #The number of possible value for the return parameter e.g. [OK, FAILURE, NO_MEM], number of possible values = 3
        cardinal_list.append(len(return_value_list))
            
        #move to the list of out parameter if any
        if stub_spec.has_key('OUT'):
            for out_param_dic in stub_spec['OUT']:
                out_value_list = [(value_dic['VAL'],value_dic['PRIORITY']) for value_dic in out_param_dic['VALUES']]
                aDic = {}
                if stub_spec.has_key('DATA_MODEL_PARAM'):
                    aDic['DATA_MODEL_PARAM'] = stub_spec['DATA_MODEL_PARAM']
                aDic['STUB'] = stub_spec['NAME']
                aDic['NAME'] = out_param_dic['NAME']
                aDic['VALUES'] = out_value_list
                aDic['TYPE'] = out_param_dic['TYPE']
                extended_stubs_values_spec.append(aDic)
                #The number of possible value for this out parameter  
                cardinal_list.append(len(out_value_list))
    
    return extended_stubs_values_spec, cardinal_list

def generate_tuple(stubs_list_module, data_model_parameter_module, input_list, list_type):
    '''This function is a generator (iterator), each call return the next value. 
        1st param: the module implementing all the stub specifications, for instance stubs_list.py under test/driver/fusion
        2nd param: the module implementing parameter specifications (i.e. param_name, on which stubs it depends on etc..), for instance test/driver/upc_params.py
        3rd param: the list of parameters on which the test method under processing is depending on
       Return values: StubsDic: a dictionary of dictionaries, of the form:
                {'PDM_FS_GetPrimaryDevice':
                    {'STUB': 'PDM_FS_GetPrimaryDevice',
                     'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 314712066}, {'PRIORITY': 1, 'PARAM_NAME': 'devHandle', 'TYPE': 'PDM_DEVICES_DeviceType', 'VALUE': [1]}], 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.HardDisk.%u.ModelNumber'},
                 'SPM_API_Disk_GetProperty': 
                    {'STUB': 'SPM_API_Disk_GetProperty', 
                      'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 230817794}, {'PRIORITY': 1, 'PARAM_NAME': 'value', 'TYPE': 'uint32_t', 'VALUE': [555]}], 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.HardDisk.%u.Temperature'},
                 'PDM_DEVICES_GetModelString': 
                    {'STUB': 'PDM_DEVICES_GetModelString',
                     'PARAMS': [{'PRIORITY': 3, 'PARAM_NAME': 'RETURN', 'TYPE': 'SYSTEM_STATUS', 'VALUE': 314712066}, {'PRIORITY': 2, 'PARAM_NAME': 'model', 'TYPE': 'STRING', 'VALUE': ['ANY']}], 'DATA_MODEL_PARAM': 'Device.X_NDS_COM_Obj.HardDisk.%u.ModelNumber'}
                }
               Each key of the outter dictionary is a stub name. The maching value is a dictionary containing for each out parameter (including return parameter) a value, its priority etc...
               This value will be used to produce a test that will set these particular values for the stub specified by the key.
                     counter: the list maintaining the counter see comment below for increment_counter()
                     cardinal_list: the list containing the cardinal for each parameter, see the comment for increment_counter()
    '''
    
    global PARAMS
    global STUBS

    #import modules needed <project>_params.py and stubs_list.py (project dependent)
    try:
        module = __import__(stubs_list_module , globals(),locals(), ['STUBS'])
        STUBS = getattr(module, 'STUBS')
        module = __import__(data_model_parameter_module , globals(),locals(), ['PARAMS'])
        PARAMS = getattr(module, 'PARAMS')
    except BaseException, e:
        raise Exception('Exception raised while trying to load module:' + str(e))
    
    #for each parameter, get the list of stub specs, if the input list is of STUBS type,
    #get the stub spec for each stub in the list
    stub_specs = get_stub_specs_from_input_list(input_list, list_type)

    #Make the extended value spec and the cardinal list see comment in the body of the function
    ex_stubs_values_spec, cardinal_list = make_extended_stub_specs(stub_specs)
           
    counter = [] 
    #This is the way we know which values have been already outputted:
    # we increment a counter that starts at the lowest value for each parameter,
    # when it make a full cycle it means we outputted all the possible value for a given 
    # parameter. For instance:
    # if we have the following cardinal list for 2 parameters say, 'l_picture_format'  and 'return' in the example of make_extended_stub_specs() doc : [2,3] it means that
    # 'l_picture_format' has 2 possible values and 'return' has 3 possible values.
    # The counter will be increment by one at each iteration. In details:
    # i = 0 ==> counter = [0,0]
    # i = 1 ==> counter = [0,1]
    # i = 2 ==> counter = [0,2]
    # i = 3 ==> counter = [1,0]
    # i = 4 ==> counter = [1,1]
    # i = 5 ==> counter = [1,2]
    # i = 6 ==> counter = [0,0] ==> end of processing
    def increment_counter():
        #we start by last significant digit of the tuple, the way I do that is somewhat
        #overkill (list comprehension) but  [].reverse() does not produce the intuitive expected
        #result. I basically iterate from the last element to the first.
        for index in [-i for i in range(1,len(cardinal_list) + 1)]: 
            modulus = cardinal_list[index]
            counter[index] = (counter[index] + 1) % modulus
            if counter[index]:
                break
    
    while counter != [0 for i in cardinal_list]:
        if not counter:
            counter = [0 for i in cardinal_list]
        aList = []
        StubsDic = {}
        aDic = {}
        #mapping between the counter value and the matching stub value
        for i in range(0, len(counter)):
            #print i
            stub_param_spec = ex_stubs_values_spec[i]
            if not StubsDic.has_key(stub_param_spec['STUB']):
                StubsDic[stub_param_spec['STUB']] = {'STUB':stub_param_spec['STUB'], 'PARAMS':[]} #The key of the dictionary is the stub name and the value its parameters
                if stub_param_spec.has_key('DATA_MODEL_PARAM'):
                    StubsDic[stub_param_spec['STUB']]['DATA_MODEL_PARAM'] = stub_param_spec['DATA_MODEL_PARAM']
            
            #This is the parameter list that is owned by this stub
            StubsDic[stub_param_spec['STUB']]['PARAMS'].append({'PARAM_NAME':stub_param_spec['NAME'],
                                                     'VALUE':stub_param_spec['VALUES'][counter[i]][0], #the value
                                                     'PRIORITY':stub_param_spec['VALUES'][counter[i]][1], #the priority
                                                     'TYPE':stub_param_spec['TYPE']})
        yield StubsDic, counter, cardinal_list
        increment_counter()
        
        
if __name__ == '__main__':
    once = False
    for t, c, d in generate_tuple('fusion.stubs_list', 'upc.upc_params',['Device.X_NDS_COM_Obj.HardDisk.%u.ModelNumber','Device.X_NDS_COM_Obj.HardDisk.%u.Temperature']):
        if not once:
            print 'Cardinal list:', d
            once = True
        print 'Counter:', c
        print t
        print ''
        
         
    
        
        
                
            
            
        
            
            
        
    
    
    
        
