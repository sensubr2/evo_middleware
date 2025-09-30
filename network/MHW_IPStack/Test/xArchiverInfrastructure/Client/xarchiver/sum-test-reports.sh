#!/bin/bash

find . -name *.xml -print -exec  grep -o test_cases_[a-z]*=\"[0-9]*\" \{\} \;