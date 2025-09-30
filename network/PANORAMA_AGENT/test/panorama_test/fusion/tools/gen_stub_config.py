import sys, traceback, os

from stubs.default_values import *
from status import *
from stubs_list import  *
#from test import  *

def getNextTuple(args = None):
    try:
        if args:
            return filter(lambda d: d['PRIORITY'] == 1, args)
        else:
            pass
    except:
        pass


PRIORITY  = sys.argv[1]
DEST_PATH = sys.argv[2]

if not os.path.exists(DEST_PATH):
    raise Exception('Cannot find destination directory')

f = open(DEST_PATH + '/' + 'fusion_stubs.cfg','w')

f.write('[FUNCTIONS]\n')
f.write('N_FUNCTIONS=%s\n' %(len(STUBS)))

vlist_debug = []
d_debug = {}
stub_number = 1
for stub_spec_dict in STUBS:
    #write the function name in the config file
    f.write('NAME%d="%s"\n' %(stub_number,stub_spec_dict['NAME']))
    stub_number += 1

f.write('\n')
for stub_spec_dict in STUBS:
    f.write('[' + stub_spec_dict['NAME'] + '_R' + ']\n')
    f.write('TYPE=')
    f.write('"' + stub_spec_dict['RETURN']['TYPE'] + '"\n')
    f.write('VALUE=')
    val_list = stub_spec_dict['RETURN']['VALUES']
    value_of_interest = filter(lambda d: d['PRIORITY'] == PRIORITY, list(val_list))
    f.write('"%s"\n\n' %(val_list[0]['VAL'])) 
    
    try :
        out_list = stub_spec_dict['OUT']
        f.write('[' + stub_spec_dict['NAME'] + '_OUT' + ']\n')
        f.write('N_OUTS=%d\n\n' %(len(out_list)))
        out_number = 1
        
        for out_p_dict in out_list :
            d_debug = out_p_dict
            f.write('NAME%d="%s"\n' %(out_number,out_p_dict['NAME']))
            f.write('TYPE%d="%s"\n' %(out_number,out_p_dict['TYPE']))
            f.write('SIZE%d=%d\n' %(out_number, out_p_dict['SIZE']))
            v = getNextTuple(out_p_dict['VALUES'])
            value_list = v[0]['VAL'] # a list of vectors, vector (which is actually a list) element could be a literal or a dictionary 
            vlist_debug = value_list
            
            f.write('OBJECT_TYPE%d="' %(out_number))
            if isinstance(value_list[0], dict):
                f.write('struct"\n')
                f.write('N_FIELDS%d=%d\n' %(out_number, len(out_list[0]['VALUES'][0]['VAL'][0])))
            else:
                f.write('primitive"\n')
          
            s = ''
            separator = ';'
            for elem in value_list:
                if not isinstance(value_list[0], dict): # a list of literals
                    s += '%s%s' %(elem, separator)
                else:
                    for t in elem.items():
                        s+='%s:%s,' %t
                        #remove the extra ',' not needed
                    s = s.strip(',')
                    s += separator
            #remove the extra ',' not needed
            s = s.strip(separator) 
            f.write('VALUE%d="%s"\n\n' %(out_number, s))
            out_number += 1
        
    except:
        pass
    
    try :
        in_list = stub_spec_dict['IN']
        f.write('[' + stub_spec_dict['NAME'] + '_IN' + ']\n')
        f.write('N_INS=%d\n\n' %(len(in_list)))
        in_number = 1
        
        for in_p_dict in in_list :
            d_debug = in_p_dict
            f.write('NAME%d="%s"\n' %(in_number,in_p_dict['NAME']))
            f.write('TYPE%d="%s"\n' %(in_number,in_p_dict['TYPE']))
            f.write('SIZE%d=%d\n' %(in_number, in_p_dict['SIZE']))
            
            f.write('OBJECT_TYPE%d="' %(in_number))
            if isinstance(in_p_dict['VAL'], dict):
                f.write('struct"\n')
                f.write('N_FIELDS%d=%d\n' %(in_number, len(in_p_dict['VAL'])))
            else:
                f.write('primitive"\n')
            #remove the extra ',' not needed
            in_number += 1
        
    except:
        pass
    f.write('\n')
   
