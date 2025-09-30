#! /bin/bash

#convert a PEM certificate to HEX representation
hexdump -C $1 | awk '{gsub($1,"");print $0}' | sed -e 's/|.*|//g; s/\s*//g;' | tr -d '\n'
