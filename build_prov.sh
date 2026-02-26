#!/bin/bash

idf.py -B build_prov -D SDKCONFIG=sdkconfig.prov build flash monitor
