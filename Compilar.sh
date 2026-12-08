#!/bin/bash
set -e

mkdir -p bin
echo "Compilando Ilusio..."

gcc src/*.c -o bin/ilusio -Isrc -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -Wall

echo "¡Compilación exitosa!"

if [ "$1" == "run" ]; then
    ./bin/ilusio
fi
