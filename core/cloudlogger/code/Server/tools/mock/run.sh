#!/bin/bash

nohup python3 -m http.server 8081 &

sleep 2

curl -X GET "http://localhost:8081/middleware/test/connectionState"
