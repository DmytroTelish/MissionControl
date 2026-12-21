# Motion Check

A standalone Switch homebrew app for comparing the tilt reported by a single Joy-Con or Pro Controller. This uses the console's six-axis sensor API. It works with stock or emulated controllers and needs no changes to MissionControl. It writes no data or settings.

Copy `MotionCheck.nro` to `/switch/MotionCheck/MotionCheck.nro` on the SD card. Connect the controller in **Change Grip/Order**, then launch **Motion Check** from the Homebrew Menu. Check the player and controller type at the top right.

## Run the test

1. Hold the controller level with the buttons facing up. Press and release **SL + SR** (L1 + R1 on a DualSense in sideways Joy-Con mode) or **L + R** on a Pro Controller. This selects that controller, zeros the display and clears its peaks.
2. Slowly raise only the trigger edge. Try to stop on the first green line, hold still for a second and return to level. Note which trace moved, its sign, peak and how steady it was during the hold.
3. Recenter. Repeat by lifting only the right edge. The other trace should dominate. Compare both tests with a real Joy-Con if available. Hold it sideways with its rail facing away, then repeat with its trigger pointing away to compare orientations.
4. Use **+** or **−** to exit. To share a result, take a picture during the hold or immediately after the return. Include the movement direction and which controller you tested.

Blue and orange show the console's X and Y acceleration components as tilt angles relative to your starting position. The green lines are ±15 degrees, with a one-degree target band. **Peak** records the largest absolute angle on each axis. The number after **+** is how far the peak passed 15 degrees. **0.5s range** is the larger of the two peak-to-peak changes over the last half second. Use it to judge stability once you've stopped moving.

The graph covers four seconds and clips at ±30 degrees. The numbers keep the full readings. A rapid push or shake also changes acceleration, so move slowly. The meter measures what the Switch reports. It cannot separate hand movement from sensor error, measure end-to-end latency or reproduce a game's own filtering.

## Build

With devkitA64, libnx and the Switch tools installed, run `make -C motion-check` at the repository root. Run `sh test/joycon/run.sh` for the host checks.
