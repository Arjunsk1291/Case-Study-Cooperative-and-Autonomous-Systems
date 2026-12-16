# Case-Study-Cooperative-and-Autonomous-Systems

This branch adds a simulation workspace for CAS Box B3 / WAVE ROVER R07 alongside the existing ESP32 sensor-box firmware.

## Start here
- [Simulation documentation](simulation/README.md)
- [TH Deggendorf Block B → Block H terrain (schematic JSON)](simulation/terrain/dit_deggendorf_b_to_h.json)
- [Interactive 2D simulator](simulation/tools/r07_campus_sim.py)
- [ROS 2 / Gazebo Classic R07 robot model](simulation/ros2_ws/src/r07_description/urdf/r07_rover.urdf.xacro)
- [Campus world for Gazebo](simulation/ros2_ws/src/r07_simulation/worlds/dit_b_to_h.world)

## Important accuracy notes
- The known rover footprint represented in the simulation is 0.30 m long × 0.20 m wide.
- CAS Box dimensions, wheel track/radius, sensor bearings/mounting points and metric campus geometry are editable estimates where not measured.
- The campus diagram is not surveyed. The B → H route is a candidate path-planner test; confirm entrances, walkways, terrain and obstacles before using a real rover.
- The main ESP32 firmware and rover firmware are not changed by the simulation additions.

## CAS box firmware v13–v31
Each version has a detailed README (changes, flashing, dashboard, simulation, field results, videos): see [`firmware/versions/`](firmware/versions/). Current version on the rover: **v31** ([README](firmware/versions/v31/README.md)). Mission overview: [`cas_box_mission/README.md`](cas_box_mission/README.md).
