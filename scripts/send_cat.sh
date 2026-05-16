#!/bin/bash

cat $1 | nc -C 127.0.0.1 8080
