var shell = WScript.CreateObject("WScript.Shell");
var fso = new ActiveXObject("Scripting.FileSystemObject");

//shell.CurrentDirectory;

var className = WScript.Arguments.Named.Item("class");
var namespace = WScript.Arguments.Named.Item("namespace");
//break namespace up
var namespaces = namespace.split("::");
var upperCaseCatcher = /([A-Z][a-z0-9_]*)/g;
var result;
var classParts = new Array;
var tab = "    ";
if(WScript.Arguments.Named.Exists("tabs")) {
    tab = WScript.Arguments.Named.Item("tabs");
}

while((result = upperCaseCatcher.exec(className)) != null) {
    classParts.push(result[1]);
}

var cppFile = fso.CreateTextFile(className + ".cpp", 1);
var hFile;

if(fso.FolderExists("inc")) {
	//create the header in this folder
	hFile = fso.CreateTextFile("inc/" + className + ".h", 1);
} else {
	//assume flat file structure and create .cpp and .h together
	hFile = fso.CreateTextFile(className + ".h", 1);
}

function writeCopyrightNotice(file) {
    file.WriteLine("/*");
    file.WriteLine(" * Copyright (c) 2011: NDS Limited ");
    file.WriteLine(" *");
    file.WriteLine(" * P R O P R I E T A R Y  &  C O N F I D E N T I A L");
    file.WriteLine(" *");
    file.WriteLine(" * The copyright of this code and related documentation together with any ");
    file.WriteLine(" * other associated intellectual property rights are vested in NDS Limited and");
    file.WriteLine(" * may not be used except in accordance with the terms of the licence that you");
    file.WriteLine(" * have entered into with NDS Limited. Use of this material without an express");
    file.WriteLine(" * licence from NDS Limited shall be an infringement of copyright and any other");
    file.WriteLine(" * intellectual property rights that may be incorporated with this material.");
    file.WriteLine(" *");
    file.WriteLine(" * $Id: $");
    file.WriteLine(" */");
    file.WriteBlankLines(1);
}

writeCopyrightNotice(cppFile);
writeCopyrightNotice(hFile);

function writeUpperCaseDefine(file) {
    for(var i=0;i<classParts.length;++i) {
        hFile.Write(classParts[i].toUpperCase() + "_");
    }
}

hFile.Write("#ifndef __");
writeUpperCaseDefine(hFile);
hFile.WriteLine("H__");
hFile.Write("#define __");
writeUpperCaseDefine(hFile);
hFile.WriteLine("H__");
hFile.WriteBlankLines(1);

function writeNamespaceStart(file) {
    for(var x=0;x<namespaces.length;++x) {
        file.WriteLine("namespace " + namespaces[x] + " {");
    }
};

function writeNamespaceEnd(file) {
    //break namespace up
    var namespaces = namespace.split("::");
    for(var x=namespaces.length - 1;x>0;--x) {
        file.WriteLine("} //namespace " + namespaces[x]);
    }
    file.WriteLine("} //namespace " + namespaces[0]);
};

cppFile.WriteLine("#include \"" + className + ".h\"");
cppFile.WriteBlankLines(1);
writeNamespaceStart(cppFile);
//populate the file with header and empty structors
cppFile.WriteBlankLines(1);
cppFile.WriteLine(className + "::" + className + "() {");
cppFile.WriteLine("}");
cppFile.WriteBlankLines(1);
cppFile.WriteLine(className + "::~" + className + "() {");
cppFile.WriteLine("}");
cppFile.WriteBlankLines(1);
writeNamespaceEnd(cppFile);
cppFile.WriteBlankLines(1);

writeNamespaceStart(hFile);
//populate the file with the basic template
hFile.WriteBlankLines(1);
hFile.WriteLine("class " + className + " {");
hFile.WriteLine("public:");
hFile.WriteLine(tab + className + "();");
hFile.WriteLine(tab + "~" + className + "();");
hFile.WriteLine("private:");
hFile.WriteLine(tab + "//todo:");
hFile.WriteLine("};");
hFile.WriteBlankLines(1);

writeNamespaceEnd(hFile);
hFile.WriteBlankLines(1);
hFile.Write("#endif //__");
writeUpperCaseDefine(hFile);
hFile.WriteLine("H__");


