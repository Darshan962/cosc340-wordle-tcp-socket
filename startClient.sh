#!/usr/bin/env bash

if [ "$#" -ne 2 ]; then
    echo "Usage: ./startClient.sh HOST PORT"
    exit 1
fi

gcc -Wall -Wextra -o client client.c

if [ $? -ne 0 ]; then
    echo "ERROR: client could not be compiled"
    exit 1
fi

./client "$1" "$2"
