#!/usr/bin/env bash
# run_campus_videos.sh - records full-screen (laptop screen 1920x1080) videos of the campus digital twin in RViz 2.
#   bash run_campus_videos.sh [scenario ...]     default: opensea opensea_weather opensea_people pillar corridor
# Videos -> ../../PPT/sim_videos/<scenario>.mp4 (local only, not pushed). Laptop-only: nothing is sent to the box/rover.
# Processes are stopped by their PIDs (never pkill -f).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"; OUT="$HERE/../../PPT/sim_videos"; mkdir -p "$OUT"
TMP="${TMPDIR:-/tmp}/campus_twin.$$"; mkdir -p "$TMP"
SCEN=("$@"); [ ${#SCEN[@]} -eq 0 ] && SCEN=(opensea opensea_weather opensea_people pillar corridor)
SPEED="${SPEED:-3}"
set +u; source /opt/ros/jazzy/setup.bash; set -u
export DISPLAY="${DISPLAY_TWIN:-:1}"
cd "$HERE"
python3 rover_urdf.py > "$TMP/rover.urdf"
ros2 run robot_state_publisher robot_state_publisher --ros-args -p robot_description:="$(cat "$TMP/rover.urdf")" > "$TMP/rsp.log" 2>&1 &
RSP=$!
cleanup() { kill $RSP ${RVIZ:-} ${SIM:-} ${REC:-} 2>/dev/null; }
trap cleanup EXIT
for s in "${SCEN[@]}"; do
  rviz2 -d campus_sim.rviz > "$TMP/rviz_$s.log" 2>&1 & RVIZ=$!
  for i in $(seq 1 30); do xwininfo -root -tree 2>/dev/null | grep -q 'RViz' && break; sleep 1; done
  rm -f "$TMP/done_$s"
  SIM_DONE_FILE="$TMP/done_$s" python3 campus_sim_rviz.py --scenario "$s" --speed "$SPEED" --start-delay 5 --linger 6 > "$TMP/sim_$s.log" 2>&1 & SIM=$!
  sleep 3
  python3 record_screen.py "$OUT/$s.mp4" --until "$TMP/done_$s" --max 400 --fps 20 > "$TMP/rec_$s.log" 2>&1 & REC=$!
  wait $SIM; wait $REC
  kill $RVIZ 2>/dev/null; wait $RVIZ 2>/dev/null; RVIZ=""; SIM=""; REC=""
  echo "$s: $(cat "$TMP/done_$s" 2>/dev/null) | $(tail -n 1 "$TMP/rec_$s.log")"
done
