from framework import pan_unittest
from framework import active_pan_wrapper
from framework.fw_common import test_logger
from framework.CPE import CPE
from framework.pan_const import *

import os
import time
import urllib2
import unittest2

from xml.dom import minidom
from xml.dom import Node

doc = minidom.getDOMImplementation().createDocument(None, None, None)

class ParamTree:
    
    indentCount=0
    
    class ParamTreeObjNode:
        def __init__(self, name):
            self.name=name
            self.staticChildren={}
            self.dynamicChildren={}
            
        def __repr__(self):
            rv=' '*ParamTree.indentCount*4 + self.name + '\n'
            ParamTree.indentCount += 1
            for d in [self.dynamicChildren, self.staticChildren]:
                l=d.items()
                l.sort()
                for k,v in l:
                    rv += repr(v)
            ParamTree.indentCount -= 1
            return rv

        def deepCompare(self, other, compareDict, fullPath):
            fullPath += '%s.'%self.name
            if type(self) != type(other):
                compareDict['badStructure'].append(fullPath)
            else:
                allStatic=set(self.staticChildren.keys()).union(other.staticChildren.keys())
                for s in allStatic:
                    l=self.staticChildren.get(s)
                    if l is None:
                        compareDict['rightOnly'].append(fullPath+s)
                        continue
                    r=other.staticChildren.get(s)
                    if r is None:
                        compareDict['leftOnly'].append(fullPath+s)
                        continue
                    l.deepCompare(r, compareDict, fullPath)
                for i,c in self.dynamicChildren.items():
                    #other is always the refernece
                    template=other.dynamicChildren.get('0')
                    if template is None:
                        compareDict['leftOnly'].append(fullPath+i)
                    else:
                        c.deepCompare(template, compareDict, fullPath)
                    
    class ParamTreeParamNode:
        def __init__(self, name, access, paramType):
            self.name = name
            self.access = access
            self.paramType = paramType
            
        def __repr__(self):
            return '%s%s %s %s\n'%(' '*ParamTree.indentCount*4, self.name, self.access, self.paramType)

        def deepCompare(self, other, compareDict, fullPath):
            fullPath += self.name
            if type(self) != type(other):
                compareDict['badStructure'].append(fullPath)
            else:
                if self.access != other.access:
                    compareDict['wrongAccess'].append((fullPath, self.access, other.access))
                if self.paramType != other.paramType:
                    compareDict['wrongType'].append((fullPath, self.paramType, other.paramType))
            
            
    def __init__(self, name):
        self.root=self.ParamTreeObjNode(name)

    def addObj(self, objName):
        currentNode=self.root
        for nodeName in objName.split('.'):
            if nodeName != '':
                childrenDict = currentNode.staticChildren
                if nodeName.isdigit():
                    childrenDict = currentNode.dynamicChildren

                try:
                    currentNode=childrenDict[nodeName]
                except:
                    childrenDict[nodeName] = self.ParamTreeObjNode(nodeName)
                    currentNode=childrenDict[nodeName]
        return currentNode
                
    def addParam(self, paramName, access, paramType):
        obj,param=paramName.rsplit('.',1)
        addPos=self.addObj(obj)
        addPos.staticChildren[param] = self.ParamTreeParamNode(param, access, paramType)
                
    def __repr__(self):
        return repr(self.root)

    def deepCompare(self, other):
        compareDict={'leftOnly':[], 'rightOnly':[], 'wrongAccess':[], 'wrongType':[], 'badStructure':[]}
        self.root.deepCompare(other.root, compareDict, '')
        return compareDict

class ZONDataModelTest(pan_unittest.PanTestCase):

    
    '''
    classdocs
    '''

    def __init__(self, methodName='runTest'):
        super(ZONDataModelTest, self).__init__(methodName)
        if os.environ.get('TRANSPORT'):
            from framework.fw_common import active_pan_wrapper
        self.xmlTree=ParamTree('Reference')

    def updateProfileAndLoadRoot(self, profile):
        if (profile == "ZON"):
             active_pan_wrapper.updateConfigFile(('generic','dm_file_name','/NDS/config/ZOM_DM.csv'))
             self.root = minidom.parse('zon/mha/ZON_DM.xml')            

        for model in self.root.getElementsByTagName('model'):
            if model.getAttribute('name') != 'X_NDS_COMDevice:1.0':
                continue
            for obj in model.getElementsByTagName('object'):
                objName=obj.getAttribute('name')
                self.xmlHandleParams(objName, obj)
                for compRef in obj.getElementsByTagName('component'):
                    compName=compRef.getAttribute('ref')
                    for comp in self.root.getElementsByTagName('component'):
                        if comp.getAttribute('name') != compName:
                            continue
                        self.xmlHandleParams(objName, comp)
                        break
        #print self.xmlTree    
        


    def _startToInform(self):
        active_pan_wrapper.updateConfigFile(('files','default_storage_dir','/NDS/config/'))
        if active_pan_wrapper.isInit:
            active_pan_wrapper.sendDict({'CONN_REQUEST':'Yalla'})
        else:
            active_pan_wrapper.init(self.acs.url)
        test_logger.debug('init sent')
        return self.cpe.waitForInform()

    def testParamsAccessAndTypeZON(self):
        self.checkParamsAccessAndType("ZON")

    def _testParmAccessAndTypeEmptyDM(self):
        self.checkParamsAccessAndType("Kuku", True)
        
    
    def checkParamsAccessAndType(self, profile, isEmpty=False):
        self.updateProfileAndLoadRoot(profile)
        if (isEmpty == True):
            with self.assertRaises(Exception):
                self.cpe.waitForInform(1)
            profile = 'GW'        
            self.updateProfileAndLoadRoot(profile)
        self._startToInform()
        actualTree=ParamTree('Actual')
        for p,a in self.cpe.GetParameterNames('Device.',0):
            if p == 'Device.DeviceSummary':
                #PATCH - until node is added to XML
                continue
            
            if p.endswith('.'):
                actualTree.addObj(p)
                continue
            
            valDom=self.cpe.XGetParameterValues([p])
            paramType=valDom.getElementsByTagName('Value')[0].getAttribute('xsi:type')[4:]
            if a == 'true':
                a='readWrite'
            else:
                a='readOnly'
            actualTree.addParam(p, a, paramType)
        #print actualTree
        compareDict=actualTree.deepCompare(self.xmlTree)
        for n,l in compareDict.items():
            for p in l:
                test_logger.debug(n+str(p))
                if (len(l)>0):
                    print l
            self.assertEqual(len(l),0)
        active_pan_wrapper.setRunLevelRequest(SYSINIT_SHUTDOWN)            

    def xmlHandleParams(self, prefix, node):
        for p in node.getElementsByTagName('parameter'):
            syntax=p.getElementsByTagName('syntax')[0]
            for c in syntax.childNodes:
                if c.nodeType == Node.ELEMENT_NODE and c.nodeName != 'list':
                    break
            self.xmlTree.addParam((prefix+p.getAttribute('name')).replace('{i}','0'), p.getAttribute('access'), c.nodeName if c.nodeName!='dataType' else 'string' )

    def tearDownClass(cls):
        if active_pan_wrapper.isInit:
            active_pan_wrapper.term()
        sleep(10)
        active_pan_wrapper.echo("~~~~DONE_TESTING")

if __name__ == '__main__':
     unittest2.main(verbosity=2)

