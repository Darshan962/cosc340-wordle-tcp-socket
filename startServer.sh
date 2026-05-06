#!/usr/bin/env bash

if [ "$#" -ne 1 ]; then
    echo "Usage: ./startServer.sh PORT"
    exit 1
fi

gcc -Wall -Wextra -o server server.c

if [ $? -ne 0 ]; then
    echo "ERROR: server could not be compiled"
    exit 1
fi

./server "$1"
