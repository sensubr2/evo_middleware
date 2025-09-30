#! /usr/local/bin/python

import xml.dom.minidom
from optparse import OptionParser
from sys import argv
import copy
from exceptions import IndexError
import os
import pickle
import fnmatch
import csv
from string import maketrans

# groups is used by few classes in this file
groups=set()
groupEnum = lambda c: 'PAN_GROUP_%s'%c

def convertNameIndexes(name):
    return name.replace('{i}','%u')

# Parsing steps
class TmTag:
    
    fields='nickname group forcedInform forcedString notificationSupported enumIndex'.split()
    
    def __init__(self, **kwargs):
        for f in TmTag.fields:
            setattr(self, f, kwargs.get(f, ''))
    
    @classmethod    
    def fromXml(cls, nodeX, pathname):
        d = {}            
        for tmX in nodeX.getElementsByTagName('tmns:tmTag'):
            if tmX.parentNode != nodeX:
                continue
            for f in TmTag.fields:
                d[f] = tmX.getAttribute(f)
            break
        
        return cls(**d)

    def normalize(self, parentTag):
        if parentTag is None:
            return
        if parentTag.nickname != '':
            if self.nickname != '':
                self.nickname = '_' + self.nickname
            self.nickname = parentTag.nickname + self.nickname
        if self.group == '':
            self.group = parentTag.group
            
    def __repr__(self):
        return ' '.join(f[0:2]+':'+getattr(self,f) for f in TmTag.fields)
        
class TaggedItem:
    
    def tagifyFromExt(self, xTags):
        xt = xTags.find(self.name)
        if xt is not None:
            self.tmTag = copy.deepcopy(xt)

class ParsedObject(TaggedItem):

    textFields='name numEntriesParam comps resolver'.split()
        
    def __init__(self, tmTag=None, **kwargs):
        if tmTag is None:
            tmTag = TmTag()
        self.tmTag = tmTag
        for tf in self.textFields:
            setattr(self, tf, '')
        for k,v in kwargs.items():
            setattr(self, k, v)
        self.resolver = None
        self.forRPATable = True
    
    @classmethod    
    def fromXml(cls, objX): 
        d = {}
        d['name'] = objX.getAttribute('name')
        numEntriesParam = objX.getAttribute('numEntriesParameter')
        if '' != numEntriesParam:
            numEntriesParam = d['name'].rsplit('.',3)[0] + '.' + numEntriesParam
        d['numEntriesParam'] = numEntriesParam
        
        comps = []
        for compX in objX.getElementsByTagName('component'):
            comps.append(compX.getAttribute('ref'))
            
        d['comps'] = ' '.join(comps)
        return cls(TmTag.fromXml(objX, d['name']), **d)
        
    def __repr__(self):
        return ' '.join(f[0:2]+':('+str(getattr(self,f))+")" for f in self.textFields) + ' ' + str(self.tmTag)
            
    def updateResolver(self, param):
        if self.resolver is None and self.numEntriesParam != '':
            self.resolver = param
            
    def rpaObjTable(self, fmt):
        '''{name}, {resolver}, {dimension}

        Unlike DM XML, in RPA object table multi instance objects are the parents of the {i}. objects 
        '''
        rv=None
        if self.forRPATable:
            res = 'PAN_PARAM_NULL'
            dim = 0
            ot = otree.path(self.name)
            for s in ot.sub:
                subPo = objects[s.name]
                if subPo.resolver is not None:
                    res = subPo.resolver.enum()
                    dim = max(subPo.name.count('{i}')-1,0)
                    break
            rv = fmt.format(name=convertNameIndexes(self.name), resolver=res, dimension=dim)
        return rv
        
    def rpaNumEntriesTable(self, fmt):
        '{name}, {resolver}, {dimension}'
        rv=None
        if self.resolver is not None:
            rv=fmt.format(name=convertNameIndexes(objects[self.name].numEntriesParam), resolver=self.resolver.enum(), dimension=max(self.name.count('{i}')-1,0))
        return rv
        
class ParsedParam(TaggedItem):
    textFields = 'access syntax name'.split()
    stringAliases = 'dataType hexBinary'.split()
    listAlias = 'list'
    basicTypes = 'unsignedInt dateTime string int boolean'.split()
    
    def __init__(self, tmTag, **kwargs):
        self.tmTag = tmTag
        self.enumVals = None
        for k,v in kwargs.items():
            setattr(self, k, v)
    
    @classmethod    
    def fromXml(cls, nodeX):
        d = {}
        isList = True
        for a in 'name access'.split():
            d[a] = nodeX.getAttribute(a)
        for s in ParsedParam.basicTypes + ParsedParam.stringAliases:
            try:
                n = nodeX.getElementsByTagName(s)[0]
                l = nodeX.getElementsByTagName(ParsedParam.listAlias)
                if len(l) == 0:
                    isList = False
                if s in ParsedParam.stringAliases:
                    s = 'string'    
                enumVals=[]
                for e in n.getElementsByTagName('enumeration'):
                    enumVals.append(e.getAttribute('value'))
                if (len(enumVals) > 0) and (isList == False):
                    d['enumVals'] = enumVals
                    s = 'enum'
                d['syntax'] = s
                break #the syntax loop
            except IndexError:
                pass
        else:
            print d['name']
            assert '''couldn't find syntax''' == ''
    
        tmTag=TmTag.fromXml(nodeX, d['name'])
        
        return cls(tmTag, **d)
        
    def __repr__(self):
        return  ' '.join(f[0:2]+':'+getattr(self,f) for f in ParsedParam.textFields) + ' ' + str(self.tmTag)
        
    def shortEnum(self):
        return '{nick}'.format(nick=self.tmTag.nickname)
        
    def enum(self):
        return 'PAN_PARAM_{type}_{short}'.format(type=self.syntax[0].upper(), short=self.shortEnum())
        
    def dcfTable(self, fmt):
        dataTypeMap = { 'unsignedInt':'uint32',
            'dateTime':'dateTime', 
            'string':'string', 
            'int':'int32', 
            'boolean':'boolean',
            'enum':'panEnum'}
        return fmt.format(enum=self.enum(), dataType=dataTypeMap[self.syntax], numIndexes=self.getNumInstanceIndexes(self.name))
        
    def rpaTable(self, fmt):
        #{name}, {enum}, {access}
        accessMap={'readOnly':'r', 'readWrite':'rw'}
        return fmt.format(enum=self.enum(), name=self.name.replace('{i}','%u'), access=accessMap[self.access])
                

    def enumValueSymbol(self, enumValue):
        return 'PAN_ENUM_{0}_{1}'.format(self.shortEnum(), enumValue.replace(' ','_').replace(':','_').replace('.','_').replace('(','_').replace(')','_').replace('/','_'))

    def getNumInstanceIndexes(self, name):
        if 'History' in name:
            attrsList = ['LastIndex', 'LastRead', 'TimeDepth', 'PollingInterval', '.TimeStamp']
            if any(x in name for x in attrsList):
                return name.count('{i}')
            else:
                return name.count('{i}')-1
        else:
            return name.count('{i}')
        

class ObjTree:
    def __init__(self, name):
        self.name = name
        self.sub = []
        
    def path(self, path, create=False):
        if self.name == path:
            return self
        for s in self.sub:
            if path.startswith(s.name):
                break
        else:
            if not create:
                print path
                print self.name
                raise IndexError()
            prefix = ''
            if path.startswith(self.name):
                prefix = self.name
            s = ObjTree(prefix + path[len(prefix):].split('.',1)[0] + '.')
            self.sub.append(s)   
        return s.path(path, create)
   
    def normalizeTags(self, parsedObjDict, parentTag=None):
        selfPo = parsedObjDict.get(self.name,None)
        if selfPo is not None:
            selfPo.tmTag.normalize(parentTag)
            parentTag = selfPo.tmTag
        for s in self.sub:
            s.normalizeTags(parsedObjDict, parentTag)
            
    def tree(self, indent=''):
        print indent, self.name
        indent += '  '
        for s in self.sub:
            s.tree(indent)
            

def getImplicitObjects(objects):
    explicit = set(objects)
    implicit = set()
    
    for o in explicit:
        while o[-1:] == '.':
            implicit.add(o)
            o = o[:o[:-1].rfind('.')+1]
            
    return list(implicit.difference(explicit))
    
def simpleTemplateRenderer(template, **kwargs):
    
    template = template.replace('{','{{')
    template = template.replace('}','}}')
    template = template.replace('<%','{')
    template = template.replace('%>','}')
    
    template = template.format(**kwargs)
    for s in template.split('\n'):
        if s.startswith('%'):
            for l in kwargs[s[1:].strip()]:
                if l is not None:
                    yield l + '\n'
        else:
            yield s + '\n'
    return
    
    
def genPanParams(params):

    template = '''
#include "libpan.h"
#ifndef <%file_def%>
#define <%file_def%>

#define PAN_PARAM_PANDB_ATTR_FLAG	(0x00000040U)
#define PAN_PARAM_PANDB_ATTRIB_Interval		(0x21U|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_MaxItems		(0x22U|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_TimeDepth	(0x23U|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_LastIndex	(0x04U|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_NumItems		(0x05U|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_LastRead		(0x26U|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_NextIndex	(0x07U|PAN_PARAM_PANDB_ATTR_FLAG)
#define PAN_PARAM_PANDB_ATTRIB_TimeStamp	(0x08U|PAN_PARAM_PANDB_ATTR_FLAG)

/* group ID */
%groupID
%groupID_LAST

/* group names */
typedef struct PAN_GROUP_NAME_TAG{
	PAN_GROUP_t group;
	const char* name;
} PAN_GROUP_NAME_t;

extern PAN_GROUP_NAME_t panGroupNameTable[PAN_GROUP_LAST];

/* parameters */
%paramsByGroups

#endif /* <%file_def%> */

'''
    
    def emitParamsByGroups(paramsByGroup):
        for g,l in paramsByGroup.items():
            yield ''
            yield '/* {0} group parameters */'.format(g)
            i = 1
            for p in l:
                v='0x{val:>04x}U'.format(val=i)
                if p.tmTag.enumIndex!='':
                    v=p.tmTag.enumIndex
                elif p.tmTag.nickname.endswith('LastIndex'):
                    v='PAN_PARAM_PANDB_ATTRIB_LastIndex'
                elif p.tmTag.nickname.endswith('LastRead'):
                    v='PAN_PARAM_PANDB_ATTRIB_LastRead'
                elif p.tmTag.nickname.endswith('TimeDepth'):
                    v='PAN_PARAM_PANDB_ATTRIB_TimeDepth'
                #elif p.tmTag.nickname.endswith('Interval'):
                    #v='PAN_PARAM_PANDB_ATTRIB_Interval'
                elif p.tmTag.nickname.endswith('NumItems'):
                    v='PAN_PARAM_PANDB_ATTRIB_NumItems'
                elif p.tmTag.nickname.endswith('NextIndex'):
                    v='PAN_PARAM_PANDB_ATTRIB_NextIndex'
                elif p.tmTag.nickname.endswith('_TimeStamp'):
                    v='PAN_PARAM_PANDB_ATTRIB_TimeStamp'                    
                else:
                    i+=1
                yield '#define {enum:<45} ((PAN_PARAM)(PAN_PARAM_GROUP_ID_TO_MASK(PAN_GROUP_{group})|{val}))'.format(enum=p.enum(), group=g, val=v)
    def emitGroupID(groups, firstId):
        i = firstId
        for g in groups:
            yield '#define {0:<30} ((PAN_GROUP_t){1:d}U)'.format(groupEnum(g), i)
            i+=1
    def emitGroupID_LAST(groupsNumber):
		yield '#define PAN_GROUP_LAST ((PAN_GROUP_t){0:d}U)'.format(groupsNumber)    
    #groups=set()
    for p in params:
        groups.add(p.tmTag.group)
    
    if options.partial:
        firstGroupID = 0
        partialDM.firstGroupID = len(groups)
    else:
        firstGroupID = partialDM.firstGroupID
        
    paramsByGroup = {}
    for g in groups:
        paramsByGroup[g] = []
    
    for p in params:
        try:
            l = paramsByGroup[p.tmTag.group]
            p.index = len(l) + 1
            l.append(p)
        except:
            pass
            
    filename='pan_params' + ('_partial' if options.partial else '') + '.h'
    with open(options.out+'/'+filename, 'w') as f:        
        f.writelines(simpleTemplateRenderer(template, file_def=filename.replace('.','_').upper(),
            groupID = emitGroupID(groups, firstGroupID),
            groupID_LAST = emitGroupID_LAST(len(groups)),
            paramsByGroups = emitParamsByGroups(paramsByGroup)))

        
def genRpaTable(objects, params):
    
    template = '''
#include "pan_common.h"
#include "tr069_cfg.h"
#include "tr069_rpc_common.h"
#include "pan_params<%partial_suffix%>.h"
#include "pan_enums<%partial_suffix%>.h"    
#include "dbds.h"
#include "dcf.h"
#include "mt_cwmp.h"    

static TR069_CFG_PARAM params[] = {
%tr069Params
};

TR069_CFG_PARAM_LIST g_tr069CfgParamList<%partial_suffix%> = {
	.param = params,
	.num = sizeof(params)/sizeof(params[0])
};

static TR069_CFG_OBJECT objects[] = {
%tr069Objects
};

struct TR069_CFG_OBJECT_LIST g_tr069CfgObjectList<%partial_suffix%> = {
	.objects = objects,
	.len = sizeof(objects)/sizeof(objects[0])
        };

static TR069_CFG_NUMBER_PARAM numberParams[] = {
%tr069NumParams
};

struct TR069_CFG_NUMBER_PARAM_LIST g_tr069CfgNumberParamsList<%partial_suffix%> = {
	.params = numberParams,
	.len = sizeof(numberParams)/sizeof(numberParams[0])
};

static PAN_PARAM_METADATA panParamMetadata[] = {
%panParamMetadata
};

struct PAN_PARAM_METADATA_TABLE g_panParamMetadataTable<%partial_suffix%> = {
    .rows = panParamMetadata,
 .numRows = sizeof(panParamMetadata)/sizeof(panParamMetadata[0])
};

num2str_t g_tr069CfgCwmpEvents[] = {
	{X_NDS_COM_RESET_EVENT, "M X_NDS_COM_Reset"},
	{X_NDS_COM_UNEXPECTED_SHUTDOWN_EVENT, "M X_NDS__COM_UNEXPECTED_SHUTDOWN"},
};

lookup_t event_codes_proj_lookup = {.table = g_tr069CfgCwmpEvents, .len = ARRAY_SIZE(g_tr069CfgCwmpEvents)};

cwmp_session_methods_t g_tr069CfgRpcHandlers[] = {
    {.method_string = "X_NDS_COM_Reset", .func = X_NDS_COM_RESET_Handler},
    { NULL }
};

PAN_GROUP_NAME_t panGroupNameTable[PAN_GROUP_LAST] = {
%groupNames
};


'''
    partial='_partial' if options.partial else ''
    def emitGroupNames(groups):
        for g in groups:
            yield '{{ {0:<30} , "{1}" }},'.format(groupEnum(g), g)

    with open(options.out+'/tr069_rpa_tables%s.c'%partial, 'w') as f:
        f.writelines(simpleTemplateRenderer(template, partial_suffix=partial,
            tr069Params = (p.rpaTable('\t{{"{name}", {enum}, "{access}", true}},') for p in params),
            tr069Objects = (o.rpaObjTable('\t{{"{name}", {resolver}, {dimension} }},') for o in objects),
            tr069NumParams = (o.rpaNumEntriesTable('\t{{"{name}", {resolver}, {dimension} }},') for o in objects),
            panParamMetadata = (p.dcfTable('\t{{ {enum}, "{enum}", PAN_DATATYPE_{dataType}, {numIndexes} }},') for p in params),
            groupNames = emitGroupNames(groups)
            ))
        

def emitEnums(params, funcVariant):
    i = 1
    for p in params:
        if p.enumVals is not None:
            if funcVariant==0:
                yield ''
                yield '''/* {0} values */'''.format(p.enum()).replace('-','_')
            if funcVariant==2:
                yield '''{{ {panParam} , {evDef} }},'''.format(evDef=p.enumValueSymbol(p.enumVals[0]), panParam=p.enum()).replace('-','_')
            for ev in p.enumVals:
                evDef = p.enumValueSymbol(ev)
                if funcVariant==0:
                    yield '''#define {evDef:60} ((PAN_ENUM){i}U)'''.format(evDef=evDef, i=i).replace('-','_')
                elif funcVariant==1:
                    yield '''{{ {evDef:60} , {panParam:30} , "{ev}" }},'''.format(evDef=evDef, panParam=p.enum() , ev=ev).replace('-','_')
                i += 1
                                                                                                                 
            
def genEnums(params):
    template = '''
#ifndef <%file_def%>
#define <%file_def%>
#include "libpan.h"
%enums
    

#endif

'''
    filename='pan_enums' + ('_partial' if options.partial else '') + '.h'
    with open(options.out+'/'+filename, 'w') as f:
        f.writelines(simpleTemplateRenderer(template, file_def=filename.replace('.','_').upper(),
            enums = emitEnums(params,0)))

    template = '''

#include "dcf.h"
#include "pan_params.h"
#include "pan_enums.h"

static struct DCF_ENUM_VALUE_DATA rows1[] = {
{PAN_ENUM_NULL, PAN_PARAM_NULL, ""},
%enumsConvertTable1
};

struct DCF_ENUM_VALUE_DATA_TABLE dcfEnumValueDataTable={
.rows=rows1,
.numRows=ARRAY_SIZE(rows1),
};

static struct DCF_PARAM_2_ENUM_DATA rows2[] = {
{PAN_PARAM_NULL , PAN_ENUM_NULL},
%enumsConvertTable2
};
struct DCF_PARAM_2_ENUM_DATA_TABLE dcfParam2EnumTable={
.rows = rows2,
.numRows=ARRAY_SIZE(rows2),
};

'''
    filename='pan_enums.c'
    with open(options.out+'/'+filename, 'w') as f:        
        f.writelines(simpleTemplateRenderer(template, file_def=filename.replace('.','_').upper(),
                                            enumsConvertTable1 = emitEnums(params,1),
                                            enumsConvertTable2 = emitEnums(params,2)
                                            ))
        
    
class PartialDM:
    def __init__(self, params=[], objects=[]):
        self.params = set(params)
        self.objects = set(objects)
        self.firstGroupID = 0
        
class ExternalTagging:

    def _schemaHandler(self, args):
        '''args is expected to be the schema fields:
            pattern, group, nickname, forcedString, forcedInform, notificationSupported, enumIndex
        '''
        keys=[k.strip() for k in args.split(',')]
        def rv(l):
            d=dict(zip(keys, [v.strip() for v in l.split(',')]))
            self.tags[d['pattern']] = TmTag(**d)
        return rv
    
    def __init__(self, filename):
        handlers = {'schema':self._schemaHandler}
        self.tags = {}
        try:
            with open(filename, 'r') as f:
                for l in f:
                    if '@' == l[0]:
                        hName,hArgs = l[1:].split(' ',1)
                        handler=handlers[hName](hArgs)
                    else:
                        handler(l)
        except:
            pass
        
    def find(self, pathname):
        rv = None
        try:
            rv = self.tags[pathname]
        except KeyError:
            for p,t in self.tags.items():
                if fnmatch.fnmatchcase(pathname, p):
                    rv = t
                    break
        return rv
                                                                                   

def tagifyItems(items, extTags):
    for i in items:
        tag = extTags.find(i.name)
        if tag is not None:
            i.tmTag = tag

def getDMFileNameFromXMLName(xmlFileName):
    index = xmlFileName.rfind('/')
    fileName = xmlFileName[index+1:]
    index = fileName.rfind('Model')
    csvFileName = options.out+'/'+ fileName[:index] + 'DM.csv'
    return csvFileName


def genDynamicDM(filename, **kwargs):
    dmFileName = getDMFileNameFromXMLName(filename)
#    dmFileName='dynamic_dm' + ('_partial' if options.partial else '') + '.csv'
    dataTarget = open(dmFileName, 'wb')
    writer = csv.writer(dataTarget, delimiter=',')
    total = [getTotal(**kwargs)]
    writer.writerow(total)
    for key in kwargs:
        insertIntoFile(writer, key, kwargs[key])

def insertIntoFile(writer, key, container):
    if len(container) > 1:
            writer.writerow([key, container[1]])
    else:        
        writer.writerow([key, len(container[0])])
    lst = container[0]    
    for pp in lst:
        if (key == 'params'):
            #getFlags
            flags = {'access':pp.access}
            if pp.tmTag.forcedInform is not None:
                flags['fI']=pp.tmTag.forcedInform
            if pp.tmTag.notificationSupported is not None:
                flags['nS']=pp.tmTag.notificationSupported
            itm = [pp.name.replace('{i}','%u'), getFlags(flags), pp.enum()]
            writer.writerow(itm)
        elif (key == 'objects'):
            if pp.forRPATable == True:
                res = 'PAN_PARAM_NULL'
                dim = 0
                ot = otree.path(pp.name)
                for s in ot.sub:
                    subPo = pobjects[s.name]
                    if subPo.resolver is not None:
                         res = subPo.resolver.enum()
                         dim = max(subPo.name.count('{i}')-1,0)
                         break
                itm = [pp.name.replace('{i}','%u'), 'r', res, dim]
                writer.writerow(itm)
        else: #numParams
            if pp.resolver is not None:
                #assuming those params are always read only
                itm = [pp.numEntriesParam.replace('{i}','%u'), 'r', pp.resolver.enum(), pp.resolver.name.count('{i}')-1]
                writer.writerow(itm)
           
def getTotal(**kwargs):
    total=0
    for k,v in kwargs.items():
        if len(v) > 1:
            total = total + v[1]
        else:
            total = total + len(v[0])
    return total        
    
def getType(syntax):
    type='S'
    if syntax == 'unsignedInt':
        type = 'U'
    elif syntax == 'int':
        type = 'I'
    elif syntax == 'dateTime':
        type = 'D'
    elif syntax == 'boolean':
        type = 'B'
    elif syntax == 'enum':
        type = 'E'
    return type


def getFlags(flags):
    ret=''
    for flag in flags:
        if flag == 'access':
            if (flags[flag] == 'readWrite'):
                ret = ret + 'rw'
            else:    
                ret = ret + 'r'
        elif flag == 'fI': #forcedInform
            if flags[flag] == 'true':
                ret += 'i'
        elif flag == 'nS': #notificationSuppported
            if flags[flag] == 'true':
                ret += 'n'

    return ret            

def getNumItems(type, list):
    i=0;
    for po in list:
        if type == 'numParams':
            if po.resolver is not None:
                i = i+1
        elif type == 'objects':
            if po.forRPATable == True:
                i=i+1
    return i
            

parser = OptionParser()
parser.add_option("-x", "--xml", help="TR-106 compliant file")
parser.add_option("-o", "--out", help="output path")
parser.add_option("--partial", action="store_true", dest="partial", default=False)
parser.add_option("-p", "--partial-file", dest="pkl", help="path to partial DM context file", default="./tm_partial.pkl")
parser.add_option("-t", "--tagging-file", dest="tagFile", help="path to tagging file", default=None)
(options, args) = parser.parse_args()

# Dict of ParsedObjects keyed by object's name
pobjects = {}
# list of ParsedParams
params=[]
#
untaggedParams=set()

allParams={}
objects={}

extTagging=ExternalTagging(options.tagFile)
 
xmlInputFiles=[]


#get the list of xml files:

if (os.path.isdir(options.xml)):
    filenames = os.listdir(options.xml)
    for f in filenames:
        f=str(options.xml)+'/'+f
        xmlInputFiles.append(f)
else:
    xmlInputFiles.append(options.xml)
    print xmlInputFiles


for xmlFile in xmlInputFiles:
    with open(xmlFile, 'r') as f:
        dom = xml.dom.minidom.parse(f)
        compMap = {}

        # Dict of ParsedObjects keyed by object's name
        # list of ParsedParams
        params=[]
        pobjects={}

        for o in dom.getElementsByTagName('object'):
            po = ParsedObject.fromXml(o)
            pobjects[po.name] = po
            for c in po.comps.split():
                l = compMap.get(c, [])
                l.append(po)
                compMap[c] = l
            
        for i in getImplicitObjects(pobjects.keys()):
            po = ParsedObject(name=i)
            pobjects[po.name] = po

        otree = ObjTree('-')    

        for o in pobjects.keys():
            otree.path(o, create=True)

        #get rid of the dummy root node
        otree = otree.sub[0]
     
        for po in pobjects.values():
            po.tagifyFromExt(extTagging)

        otree.normalizeTags(pobjects)
    
        numEntriesParamNames = [o.numEntriesParam for o in pobjects.values() if o.numEntriesParam != '']
    
        for p in dom.getElementsByTagName('parameter'):
            masterPP = ParsedParam.fromXml(p)
            parentX = p.parentNode
            if parentX.localName == 'object':
                obj = [pobjects[parentX.getAttribute('name')]]
            else:
                assert parentX.localName == 'component'
                obj = compMap.get(parentX.getAttribute('name'),[])
            for o in obj:
                pp = copy.deepcopy(masterPP)
                pp.name = o.name + pp.name
                if pp.name in numEntriesParamNames:
                    #ignore
                    continue
            
                pp.tagifyFromExt(extTagging)
                if pp.tmTag.forcedString == 'true':
                    pp.syntax = 'string'
                    pp.enumVals = None

                if pp.tmTag.nickname == '':
                    untaggedParams.add(pp.name)
                    continue
            
                pp.tmTag.normalize(o.tmTag)            
                params.append(pp)
    
                for po in pobjects.values():
                    if pp.name[:len(po.name)] == po.name:
                        po.updateResolver(pp)        

    # restrict object list to objects that have tagged params
    unrefObj = pobjects.keys()
    for p in params:
        unrefObj = [o for o in unrefObj if p.name.startswith(o) == False]

    for o in unrefObj:
        pobjects[o].forRPATable = False
    
    try:
        os.makedirs(options.out)
    except os.error:
        pass

    if options.partial:
        partialDM = PartialDM(params=[p.name for p in params],
           pobjects=[o.name for o in pobjects.values() if o.forRPATable == True])
    else:
        try:
            with open(options.pkl, 'r') as f:
                partialDM = pickle.Unpickler(f).load()
        except:
            partialDM = PartialDM()
        
        missingParams=untaggedParams-partialDM.params
        overlap = set([pp.name for pp in params]) & partialDM.params

        bailOut = False
        for l,n in [(missingParams, 'untagged params'),(overlap, 'retagged params')]:
            if len(l) > 0:
                bailOut = True
                print 'there are ', n, ' :'
                for i in l:
                    print i
        if bailOut:
            exit(-1)
        
        #remove objects already defined by partial DM
        for o in partialDM.objects:
            pobjects[o].forRPATable = False


    kwargs={'params':[params], 'objects':[pobjects.values(), getNumItems('objects', pobjects.values())], 'numberParams':[pobjects.values(), getNumItems('numParams', pobjects.values())]}
    genDynamicDM(xmlFile, **kwargs)


    #prepare map of params by param name
    for item in params:
        if item.name not in allParams.keys():
            allParams[item.name] = item

    for item in pobjects.values():
        if item.name not in objects.keys():
            objects[item.name]=item

    if options.partial:
        with open(options.pkl, 'w') as f:
            pickle.Pickler(f).dump(partialDM)


otree = ObjTree('-')

for o in objects.keys():
    otree.path(o, create=True)

#get rid of the dummy root node
otree = otree.sub[0]
       
otree.normalizeTags(objects)

genPanParams(allParams.values())
genRpaTable(objects.values(), allParams.values())
genEnums(allParams.values())
