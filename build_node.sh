#!/bin/bash

idf.py -B build_node -D SDKCONFIG=sdkconfig.node build flash monitor
