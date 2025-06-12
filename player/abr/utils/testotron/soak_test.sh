#!/bin/bash

# run this from the directory above UnitTests and ComponentTests

cd UnitTests;

for i in $(seq 0 1 1000); do 
   cd ../UnitTests; 
   ./UnitTests --gtest_output=xml:xml_log$i > test_log$i 2>&1; 
   cd ../ComponentTests; 
   ./ComponentTests --gtest_output=xml:xml_log$i > test_log$i 2>&1; 
   done
