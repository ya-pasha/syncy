#!/bin/bash

mkdir -p build && cd build && cmake .. -DCMAKE_BUILD_TYPE=LIVE_UNITTESTS && make
if [ $? -ne 0 ]; then
  echo "Failed to make"
  exit 1
fi

./server/test/syncy-server-test &
if [ $? -ne 0 ]; then
  echo "Failed to start server"
  exit 1
fi

sleep 1

./client/test/syncy-client-test

if [ $? -ne 0 ]; then
  echo "Failed to test client-server communication"
  exit 1
fi

./utils/test/syncy-utils-test

if [ $? -ne 0 ]; then
  echo "Failed to run syncy-utils-test"
  exit 1
fi

echo "Success"
exit 0
