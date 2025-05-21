#
# Copyright (c) Synamedia Limited 2023
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# Synamedia Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with Synamedia Limited.
# Use of this material without an express license from Synamedia Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.
#

# https://github.com/xaionaro/documentation/blob/master/golang/reduce-binary-size.md

all:
	GOOS=linux GOARCH=amd64 go build -a -gcflags=all="-l -B -wb=false" -ldflags="-w -s" -o bin/decrypt
	GOOS=windows GOARCH=amd64 go build -a -gcflags=all="-l -B -wb=false" -ldflags="-w -s" -o bin/decrypt.exe
