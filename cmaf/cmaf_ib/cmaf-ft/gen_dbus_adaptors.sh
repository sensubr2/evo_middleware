#!/bin/bash
qdbuscpp2xml -M -s cmaflistener.h -o com.cisco.vss.CmafService.xml
qdbusxml2cpp -a cmafserviceadaptor -c CmafServiceAdaptor com.cisco.vss.CmafService.xml
