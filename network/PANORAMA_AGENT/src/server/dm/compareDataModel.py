#! /usr/local/bin/python

import csv
from createDataModel import DataModelCSVBuilder
from optparse import OptionParser
import time
import sys
import os


class compareCSV:
    def __init__(self, xmlMWDir, metadataDir, outFilesDir):
        self.xmlMWDir = xmlMWDir
        self.outDir = outFilesDir
        self.metadataDir = metadataDir
        self.outFiles = os.listdir(outFilesDir)
        self.comparedList = []

    def Compare(self):
        ret = True
        mwList = os.listdir(self.xmlMWDir)
        for mw in mwList:
            if mw == "evo":
                continue # evolution is currnetly excluded
            if (os.path.isdir(self.xmlMWDir+mw)):
                xmlInputFiles = os.listdir(self.xmlMWDir+mw)
                for xmlFile in xmlInputFiles:
                    if xmlFile.endswith('.xml'):
                        if xmlFile.startswith('ZON'):
                            continue # will be built as part of tm_test/ZON build, no need to compare
                        else:
                            csvFile = self.getCSVFileNameFromXMLFileName(xmlFile)
                            if (csvFile not in self.outFiles):
                                print "Missing File: %s"%(csvFile)
                                return False
                            else:
                                generatedFile = self.getTMPOutputFileName(csvFile)
                                metadataFile = self.getMetadataFileName(self.metadataDir, mw)
                                self.csvBuilder = DataModelCSVBuilder(self.xmlMWDir+mw+'/'+xmlFile, metadataFile, self.outDir+generatedFile)
                                self.csvBuilder.build()
                                csvExistingFile = open(self.outDir+csvFile, 'rb')
                                csvGeneratedFile = open(self.outDir+generatedFile, 'rb') 
                                existingFileReader = csv.reader(csvExistingFile, delimiter=',')
                                generatedFileReader = csv.reader(csvGeneratedFile, delimiter=',')
                                if (self.compareSingleFile(existingFileReader, generatedFileReader, csvFile, generatedFile) != True):
                                    ret = False
                                else:
                                    self.comparedList.append(xmlFile)
                                csvExistingFile.close()
                                csvGeneratedFile.close()
        return ret           
                
        
    def compareSingleFile(self, existingFile, generatedFile, existingFileName, generatedFileName):
        differencesFound = False
        diffExLines={}
        diffGenLines={}
        for row in existingFile:
            genRow = next(generatedFile, None)
            if (row != genRow):
                diffExLines[row[0]]=row
                if (genRow != None):
                    diffGenLines[genRow[0]]=genRow
                differencesFound=True
        genRow = next(generatedFile, None)        
        while (genRow != None):
            diffGenLines[genRow[0]]=genRow
            differencesFound == False
            genRow = next(generatedFile, None)        
        if (differencesFound == False):
            return True
        else:
            for line in diffExLines.keys():
                for genLine in diffGenLines.keys():
                    if (line == genLine):
                        if diffExLines[line]==diffGenLines[genLine]:
                            diffExLines.pop(line)
                            diffGenLines.pop(genLine)
            if (len(diffExLines.keys())==0 and len(diffGenLines.keys())==0):
                return True
            if len(diffExLines.keys())>0:
                print "The following lines in the checked in file %s were not matched:" % existingFileName
                for line in diffExLines.keys():
                    print diffExLines[line]
            if len(diffGenLines.keys())>0:
                print "The following lines in the generated file %s were not matched:" % generatedFileName
                for line in diffGenLines.keys():
                    print diffGenLines[line]
            return False
                    
                    
                
        
    def getCSVFileNameFromXMLFileName(self, xmlFileName):
        index = xmlFileName.rfind('Model')
        csvFileName = xmlFileName[:index] + 'DM.csv'
        return csvFileName
    

    def getTMPOutputFileName(self,  inputFileName):
        ind = inputFileName.rfind('/')
        outFileName = 'gen_'+inputFileName[ind+1:]
        return outFileName

    def getMetadataFileName(self, metadataDir, mw):
        metaFile = metadataDir+'proj/upc/params.txt'
        return metaFile
        

if __name__ == '__main__':
    parser = OptionParser()
    parser.add_option("-x", "--xml", help="TR-106 compliant file")
    parser.add_option("-p", "--params", help="parameter metadata file")
    parser.add_option("-o", "--out", help="output file")

    (options, args) = parser.parse_args()


    compare = compareCSV(options.xml, options.params, options.out)
    ret = compare.Compare()
    if (ret != True):
        print "CSV files that passed verification are: %s" % ', '.join(map(str, compare.comparedList))
        sys.exit(-1)
    else:
        print "All CSV files passed verification: %s" % ', '.join(map(str, compare.comparedList))
        sys.exit(0)
        
    
    
