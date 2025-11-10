#!/bin/bash
ALL=1
DESKTOP=0 
EMBEDDED=0

while getopts 'pf' opt
do
  case ${opt} in
  p) DESKTOP=1 && ALL=0;;
  f) EMBEDDED=1 && ALL=0;;
  \?) echo " Invalid option - $OPTARG " >&2;;
  esac
done
progress() {
  local pid=$1
  local bar=''
  local i=0

  while kill -0 "$pid" 2>/dev/null; do
    bar+="="
    printf "\rRunning: [%-50s]" "$bar"
    sleep 0.1
    ((i++))
    if (( i % 50 == 0 )); then bar=''; fi
  done
  printf "\rRunning: [==================================================] Done!\n" 
}

plugin() {
cd plugin && ./build.sh -cs &
CMD_PID=$!
wait "$CMD_PID"
echo "GUI is not yet implemented"
sleep 5
cd plugin && ./build.sh -v &
CMD_PID=$!
wait "$CMD_PID"
#(cd drumbeam_firmware && ./build_embedded.sh -g)
}
firmware() {
cd firmware && ./build.sh -cb &
CMD_PID=$!
wait "$CMD_PID"
}
all() {
plugin
firmware
}

if [[ $DESKTOP = 1 ]]; then
  clear && clear
  echo "Building Desktop Project"
  plugin &
  CMD_PID=$!
  progress "$CMD_PID" &
  PROGRESS_PID=$!
  
  # Wait for the build to complete
  wait "$CMD_PID"
  
  # Check the build result
  if [ $? -ne 0 ]; then
    echo -e "\nBuild failed"
    exit 1
  else
    echo -e "\nBuild completed successfully"
    exit 0
  fi
  
  kill "$PROGRESS_PID" 2>/dev/null
  wait "$PROGRESS_PID" 2>/dev/null
fi

if [[ $EMBEDDED = 1 ]]; then
  clear && clear
  echo "Building Embedded Project"
  firmware &
  CMD_PID=$!
  progress "$CMD_PID" &
  PROGRESS_PID=$!
  
  BUILD_STATUS=$?
  # Wait for the build to complete
  wait "$CMD_PID"
  kill "$PROGRESS_PID" 2>/dev/null
  wait "$PROGRESS_PID" 2>/dev/null
fi

if [[ $ALL = 1 ]]; then
  clear && clear
  echo "Building Audio Project"
  all &
  CMD_PID=$!
  progress "$CMD_PID" &
  PROGRESS_PID=$!
  
  BUILD_STATUS=$?
  # Wait for the build to complete
  wait "$CMD_PID"
  kill "$PROGRESS_PID" 2>/dev/null
  wait "$PROGRESS_PID" 2>/dev/null
fi

printf "\nDone.\n"