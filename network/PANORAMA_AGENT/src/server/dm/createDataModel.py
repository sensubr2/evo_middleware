#! /usr/local/bin/python

import csv
import xml.dom.minidom
import re
import sys
import string
from optparse import OptionParser
from sys import argv
import os
import time


class DataModelCSVBuilder:
    def __init__(self, xmlFilename, metadataFilename, outFilename):
         #open the xml data model file
         self.dataSource = open(xmlFilename)
         self.dom = xml.dom.minidom.parse(self.dataSource)
         #open the csv PAN_PARAMS input csv file
         self.panParamMap = {}
         self.metadataFile = open(metadataFilename, 'rb')
         #open the target csv file
         self.dataTarget = open(outFilename, 'wb')
         self.writer = csv.writer(self.dataTarget, delimiter=',')
         self.objects=[]
         self.parameters=[]
         self.numberParams=[]
         self.stdParams=[]
         self.missingParams=[]
         self.completedSuccessfully = True
         self.insertedObjects = []
         self.notFoundList=[]
         #read the metadata into map
         self.readPanParamsInput()


#function that reads both input files and creates final maps from which the data is inserted into the CSV file
    def buildDataModelCSV(self): 
         objectNodes = self.dom.getElementsByTagName('object')
         for objectNode in objectNodes:
              self.getObjectParameters(objectNode)   
         self.checkNotFoundList()    
         self.addObjectNodes()

#get access from XML data
    def getParamAccess(self, access):
        if (access == 'readWrite'):
            return 'rw'
        else:
            return 'r' 

#read metadata input into metadata map        
    def readPanParamsInput(self):
        for row in self.metadataFile:
            fromRowSplit=-1
            if row.find('MAKE_PARAM_OF_DS') == 0:
                fromRowSplit=3
            elif row.find('MAKE_PARAM') == 0:
                fromRowSplit=1
            elif row.find('MAKE_PAN_DS_PARAM')==0:
                fromRowSplit=1
            if fromRowSplit>=0:
                row = row[row.index('(')+1:row.rindex(')')]
                row = row.split(',',fromRowSplit)
                if len(row) < fromRowSplit+1:
                    continue
                panParam = row[0]
                for mapping in row[fromRowSplit].split('"'):
                    if mapping == '' or mapping == ',':
                        continue
                    rowSplit=mapping.split(',')
                    if (len(rowSplit) < 5):
                        rowSplit.append(None)
                    if (len(rowSplit) < 5):    
                        rowSplit.append(None)
                    name=rowSplit[0]
                    rowSplit[0]=panParam
                    self.panParamMap[name] = rowSplit
                    
                    
#find full param name in metadata map by matching 
    def findParamName(self, paramName):
          result = []
          for item in self.panParamMap.keys():
              if paramName[-len(item):] == item:
                  result.append(item)
          if (len(result) > 1):
              print("ERROR: more then one match found, can't proceed")
              print result
              return None
          elif (len(result) < 1):
              return None
          return self.panParamMap[result[0]]
          
#fucntions to add objects, calculated from the existing params
    def addObjectNodes(self):
        for item in self.parameters:
            objNamesList  = self.getObjNames(item[0])
            for objName in objNamesList:
                if (objName not in self.insertedObjects):
                    ind = objName.find('%u')
                    notification = ''
                    if (self.NotificationSupported(item[1])):
                        notification='n'
                    if ((objName+'%u.') in self.insertedObjects):
                        metadata = [objName,'r'+notification,item[2],item[3]]
                    else:
                        metadata=[objName, 'r'+notification, 'PAN_PARAM_NULL',0]   
                    self.objects.append(metadata)
                    self.insertedObjects.append(objName)
            item.remove(item[3])
    def NotificationSupported(self, flags):
        if ('n' in flags):
            return True
        else:
            return False

    def getObjNames(self, paramName):
         result=[]
         oldIndex = 0
         index = paramName.find('.')
         while (index > 0):
             result.append(paramName[:index+oldIndex+1])
             newStr = paramName[oldIndex+index+1:]
             oldIndex = index+oldIndex+1
             index = newStr.find('.')
         result.reverse()
         return result

#goes over the XML and gets all the full parameter names
    def getObjectParameters(self, objectNode):
         #get the params that are placed under this object node:
         paramNodes = objectNode.getElementsByTagName('parameter')
         objectName = objectNode.getAttribute('name')
         for paramNode in paramNodes:
             paramName = paramNode.getAttribute('name')
             paramFullName = re.sub('{i}', '%u', str(objectName + paramName))
             paramAccess = self.getParamAccess(str(paramNode.getAttribute('access')))
             self.addParamNode(paramFullName, paramAccess)
         #get the  params that are placed under the component reference node of this object
         objectCompRefs = objectNode.getElementsByTagName('component')
         for objectCompRef in objectCompRefs:
             if objectCompRef.hasAttribute('ref'):
                 objRefName = objectCompRef.getAttribute('ref')
                 componentNodes = self.dom.getElementsByTagName('component')
                 for componentNode in componentNodes:
                     name = componentNode.getAttribute('name')
                     if (name == objRefName):
                         objParamNodes = componentNode.getElementsByTagName('parameter')
                         for paramNode in objParamNodes:
                             paramName = paramNode.getAttribute('name')
                             paramAccess = self.getParamAccess(str(paramNode.getAttribute('access')))
                             paramFullName = re.sub('{i}', '%u', str(objectName + paramName))
                             self.addParamNode(paramFullName, paramAccess)

#Adds a node into maps of params and numParms from XML and metadata
    def addParamNode(self,paramName, paramAccess):
        metadata = self.findParamName(paramName)
        if (metadata is not None):
            panParam = metadata[0]
            type=metadata[1]
            additionalData = metadata[2]
            forcedInform = None
            if len(metadata)>3:
                forcedInform = metadata[3]
            index=0
            if len(metadata)>4 and metadata[4] is not None:
                index = metadata[4]
            flags = self.getFlags(paramAccess, additionalData,forcedInform)
            if (type == 'param'):
                item = [paramName, flags, panParam, index]
                self.parameters.append(item)
            elif (type == 'numParam'):
                item = [paramName, flags, panParam, index]
                self.numberParams.append(item)
            else:
                if ((type != 'stdParam') and (paramName not in self.notFoundList)):
                    self.notFoundList.append([paramName, paramAccess])
        else:
            if (paramName not in self.notFoundList):
                self.notFoundList.append([paramName, paramAccess])

#notFoudList can contain panAttribs, virtual params and timestamp sampler params. All the other items will be eventually added
#to missingParams list and stop data model creation
    def checkNotFoundList(self):
        for item in self.notFoundList:
            paramName = item[0]
            paramAccess = item[1]
            if not self.paramIsHardCoded(paramName):
                self.missingParams.append(paramName)
                self.completedSuccessfully = False


    def  getFlags(self, access, notification, inform):
        flags = access
        if (notification == 'NotificationSupported'):
            flags = flags+'n'
        if inform == 'forcedInform':
            flags = flags + 'i' 
        return flags    
        
    

    def paramIsHardCoded(self, paramName):
        if (paramName.find('ManagementServer.') > 0):
            return True
        if (paramName.find('DeviceInfo.Description')>0) or (paramName.find('DeviceInfo.ProductClass')>0) or (paramName.find('DeviceInfo.UpTime')>0):
            return True
        return False
                
#functions that do the insertion into the final CSV file that is read by C code    
    def insertIntoCSVFile(self, values, type):
        item = [type, len(values)]
        self.writer.writerow(item)
        for value in values:
            self.writer.writerow(value)
         
         
    def inserttotalItemsAmount(self):
        totalParams = len(self.parameters)+len(self.numberParams)+len(self.objects)
        self.writer.writerow([totalParams])

    def build(self):
        self.buildDataModelCSV()
        if (self.completedSuccessfully == True):
            self.inserttotalItemsAmount()
            self.insertIntoCSVFile(self.parameters, str('params'))
            self.insertIntoCSVFile(self.numberParams, str('numberParams'))
            self.insertIntoCSVFile(self.objects, str('objects'))
            self.dataTarget.close()
        else:
            print "Failed to create Data Model file, missing Metadata for the following parameters:"
            for value in self.missingParams:
                print value
            sys.exit(-1)
    
if __name__ == '__main__':
    parser = OptionParser()
    parser.add_option("-x", "--xml", help="TR-106 compliant file")
    parser.add_option("-p", "--params", help="parameter metadata file")
    parser.add_option("-o", "--out", help="output file")
    (options, args) = parser.parse_args()

    CSVBuilder = DataModelCSVBuilder(options.xml, options.params, options.out)
    CSVBuilder.build()
    

#                    resIndex=0
#                    if len(mapping.split(','))==4:
#                        name,type,additionalData,resIndex = mapping.split(',')
#                    else:
#                        name,type,additionalData = mapping.split(',')

#self.panParamMap[name] = (panParam,type,additionalData,resIndex)
#                         metadata = [objName,'r'+notification,item[2],item[3]]
#            if len(item)>3:
#                item.remove(item[3]) # resolver index should not be used later (hence, it expects only item[0:2] and not item[0:3] )
#            resolverIndex=0
#            if len(metadata)>3 and metadata[3] is not None:
#                resolverIndex = metadata[3]
#                item = [paramName, flags, panParam, resolverIndex]
#                item = [paramName, flags, panParam, resolverIndex]
