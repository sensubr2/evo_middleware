import sys

from stubs.default_values import *
from status import *
from stubs_list import  *

g = open(sys.argv[1] + '/fusion_stubs_generated.c', 'w')

for stub_spec_dict in STUBS:
    #write the C code
    g.write(stub_spec_dict['SIGNATURE']['OUT'] + ' ' + stub_spec_dict['NAME'] + stub_spec_dict['SIGNATURE']['IN'] + '\n{\n')
    g.write('\tvoid *returnVal;\n')
    g.write('\tvoid *pParams, **ppParams;\n')
    g.write('\tchar *fmt;\n')
    g.write('\tint dimension, unit_size, i;\n')
    g.write('\tint field_size, struct_size, offset;\n')
    g.write('\tchar tmp[64];\n')
    g.write('\tchar *f;\n\n')
    g.write('''\tLOG("entering stub %s", __FUNCTION__);\n\n''')
    try:
        s = ''
        for in_param_dict in stub_spec_dict['IN']:
            g.write('''\tgetStubInParam((char *)__FUNCTION__,"%s", &pParams, &dimension, &unit_size, &fmt);\n''' %(in_param_dict['NAME']))
            g.write('\tppParams = (void **)pParams;\n')
            if in_param_dict['SIZE']>0:
                g.write('\tfor (i = 0; i < dimension; i++) {\n')
                argValue='%s[i]' % (in_param_dict['NAME'])
            else:
                g.write('\ti=0; {\n')
                argValue=in_param_dict['NAME']
            if in_param_dict['TYPE'] == 'STRING':
                g.write('\t\tsscanf(ppParams[i], fmt, &%s' %(in_param_dict['NAME'] + '[i]);\n'))
                s = '''\t\tLOG("instance %%d of %s''' %(in_param_dict['NAME'] + ''' has value : %s", i, ''')
                s += '&%s[i]);\n' %(in_param_dict['NAME'])
            else:
                g.write('\t\tmemcpy(ppParams[0], &%s,  unit_size);\n'%(argValue))
                if not isinstance(in_param_dict['VAL'], dict):
                    g.write('\t\tgetTypeProperties("%s", NULL, &field_size, &struct_size, &f, &offset);\n' % (in_param_dict['TYPE']))
                    g.write('''\t\tLOG("instance %%d of %s''' %(in_param_dict['NAME'] + ''' has value : ", i);\n'''))
                    g.write('''\t\tLOG(f, %s);\n'''%(argValue))
                else :
                    s = '''\t\tLOG("instance %%d of %s''' %(in_param_dict['NAME'] + ''' has value :", i);\n''')
                    g.write(s)
                    for t in in_param_dict['VAL'].items():
                        s = '\t\tgetTypeProperties("%s", "%s", &field_size, &struct_size, &f, &offset);\n' %(in_param_dict['TYPE'],t[0])
                        s += '\t\tsnprintf(tmp, 64, "(&%s[i])->%s: %%s", f);\n' %(in_param_dict['NAME'],t[0]) 
                        s += '\t\tLOG(tmp, (&%s[i])->%s);\n' %(in_param_dict['NAME'],t[0]) 
                        g.write(s)
                        s = ''
            g.write(s)
            g.write('\t}\n\n')
    except KeyError, e:
        pass
    try:
        s = ''
        for out_param_dict in stub_spec_dict['OUT']:
            g.write('''\tif (%s) {\n''' %(out_param_dict['NAME']))
            g.write('''\t\tgetStubOutParam((char *)__FUNCTION__,"%s", &pParams, &dimension, &unit_size, &fmt);\n''' %(out_param_dict['NAME']))
            g.write('\t\tppParams = (void **)pParams;\n')
            g.write('\t\tfor (i = 0; i < dimension; i++) {\n')
            g.write('\t\t\tint field_size, struct_size, offset;\n')
            g.write('\t\t\tchar tmp[64];\n')
            g.write('\t\t\tchar *f;\n\n')
            if out_param_dict['TYPE'] == 'STRING':
                g.write('\t\t\tsscanf(ppParams[i], fmt, &%s' %(out_param_dict['NAME'] + '[i]);\n'))
                s = '''\t\t\tLOG("instance %%d of %s''' %(out_param_dict['NAME'] + ''' has value : %s", i, ''')
                s += '&%s[i]);\n' %(out_param_dict['NAME'])
            else:
                g.write('\t\t\tmemcpy(&%s' %(out_param_dict['NAME'] + '[i], ppParams[i], unit_size);\n'))
                if not isinstance(out_param_dict['VALUES'][0]['VAL'][0], dict):
                    g.write('\t\t\tgetTypeProperties("%s", NULL, &field_size, &struct_size, &f, &offset);\n' % (out_param_dict['TYPE']))
                    g.write('''\t\t\tLOG("instance %%d of %s''' %(out_param_dict['NAME'] + ''' has value : ", i);\n'''))
                    g.write('''\t\t\tLOG(f, %s[i]);\n''' %(out_param_dict['NAME']))
                else :
                    s = '''\t\t\tLOG("instance %%d of %s''' %(out_param_dict['NAME'] + ''' has value :", i);\n''')
                    g.write(s)
                    for t in out_param_dict['VALUES'][0]['VAL'][0].items():
                        s = '\t\t\tgetTypeProperties("%s", "%s", &field_size, &struct_size, &f, &offset);\n' %(out_param_dict['TYPE'],t[0])
                        s += '\t\t\tsnprintf(tmp, 64, "(&%s[i])->%s: %%s", f);\n' %(out_param_dict['NAME'],t[0]) 
                        s += '\t\t\tLOG(tmp, (&%s[i])->%s);\n' %(out_param_dict['NAME'],t[0]) 
                        g.write(s)
                        s = ''
            g.write(s)
            g.write('\t\t}\n')
            g.write('''\t}\n\n''')
    except KeyError, e:
        pass
    
#    if stub_spec_dict['NAME'] == 'SPM_API_Network_GetNetworkConnConfV46':
#        g.write('''(void) PAN_TEST_UTILS_get_ip_uint32(SIOCGIFADDR, "eth0", &(network_conf->ip_address));''')
    
    g.write('\tgetStubReturnVal((char *)__FUNCTION__, &returnVal);\n\n')
    g.write('\tLOG("\\treturn status is %#x:",  *((SYSTEM_STATUS *)returnVal));\n\n')
    g.write('\treturn *((SYSTEM_STATUS *)returnVal);\n')
    g.write('}\n\n')
        
    
