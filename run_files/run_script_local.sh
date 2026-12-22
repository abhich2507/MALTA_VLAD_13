#!/bin/bash

if [ $HOME = "/home/vlad" ]; then
    echo "Running as user vlad"
    source ../configs/config_vlad.sh
    source "$LOCAL_GEANT"
    source "$LOCAL_ROOT"
    export $EXTRA_LOCAL

elif [ $HOME = "/Users/lucianfasselt"]; then
    echo "Running as user lucian"
    source ../configs/config_lucian.sh
else 
    echo "REVERTING TO ALMA9 cvmfs sourcing"
    source ../configs/config.sh
fi
FLAG=$1
RUN_NUM="${2:-}"

export SIMU_CONFIG=$LOCAL_PATH/configs/$FLAG

if [ $HOME = "/home/vlad" ]; then 
    cmake -DEXTRA_LIBS=uuid .. 2>&1 | tee -a sim.log 

else 
    cmake .. 2>&1 | tee -a sim.log 
fi

make 2>&1 | tee -a sim.log
$LOCAL_PATH/build/sim 2>&1 | tee -a sim.log
OUT="${SIM_OUTPUT_DIR:-Results}"
if [ -n "$RUN_NUM" ]; then
    latest_dir=$(printf "../${OUT}/local_%04d" "$RUN_NUM")
else
    latest_dir=$(ls -d ../${OUT}/local_* | sort -V | tail -n 1)
fi
mv sim.log "$latest_dir/"
