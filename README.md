# Syncy

Syncy is a cross-platform application for synchronize entities (like files) between clients by self-written point to point protocol, that use UDP under the hood.

Current state of project is develop state. The development is carried out without use of AI.

## How to build

mkdir build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && make

Development products will be placed in `server/syncy-server` and `client/syncy-client`

## How to run tests

cd ~/build && make && ctest
