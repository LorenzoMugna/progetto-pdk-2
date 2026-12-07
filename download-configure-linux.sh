#!/bin/bash

FILE=$(realpath ${BASH_SOURCE[0]})
FOLDER=${FILE%/*}

cd "$FOLDER"
if ! [ -d "linux-6.17.7-test" ]
then
    set -e
    curl https://www.kernel.org/pub/linux/kernel/v6.x/linux-6.17.7.tar.gz \
        --output linux-6.17.7.tar.gz
    tar -xf linux-6.17.7.tar.gz && rm linux-6.17.7.tar.gz
else
    echo "Download saltato"
fi

cp kernel.config linux-6.17.7/.config
make -C "linux-6.17.7" olddefconfig
