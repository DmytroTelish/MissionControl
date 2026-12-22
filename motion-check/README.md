# Motion Check

A standalone Switch homebrew app for comparing the tilt reported by a single Joy-Con or Pro Controller. This uses the console's six-axis sensor API. It works with stock or emulated controllers and needs no changes to MissionControl. It writes no data or settings.

Copy `MotionCheck.nro` to `/switch/MotionCheck/MotionCheck.nro` on the SD card. Connect the controller in **Change Grip/Order**, then launch **Motion Check** from the Homebrew Menu. Check the player and controller type at the top right.

## Compare tilt and hold

This seven-second test works in the grip you use in the game. No software grip change or level starting position is required. To compare two controllers in one run, register the real Joy-Con as player 1 and the emulated controller as player 2. Both can appear as Joy-Con R. Keep them together in a fixed position relative to each other so they turn through the same angle at the same time.

1. Press a face button on the live graph. On a left Joy-Con use a direction button. The test includes that player and the lowest-numbered other supported player, if present. Results appear in player order.
2. Get still for three seconds. On the tilt cue, tilt toward yourself by roughly 20 degrees in one smooth movement. Avoid twisting or pushing forward.
3. Stay at that angle until the results freeze. Take one photo. A face button repeats the test. Both shoulders return to the live graph. Plus or Minus exits.

The first two seconds allow time to get ready. The test uses the next second and the last second as its start and end poses.

| Reading | Meaning |
| --- | --- |
| Gravity tilt | Angle between mean gravity directions. A twist about vertical is invisible here. |
| Gyro turn | Magnitude of the integrated angular velocity during the tilt and hold, with the dominant signed axis. Use a single axis for this comparison. |
| Switch turn | Angle between the starting and ending orientation matrices from the Switch. This includes twists. |
| Halfway after cue | First display frame with half the final Switch turn. This includes reaction time. Compare only simultaneous moves. Differences of a frame or two can come from polling. |
| Past final angle | Peak Switch turn minus final Switch turn. Actual hand movement can contribute. |
| Hold ranges | Peak-to-peak variation of each angle from the starting pose during the final second. |
| Gyro at start | Root mean square angular speed in the still second before the cue. |
| Samples / missed | Observed sensor states per second and skipped sample numbers. Skips can happen in the app or OS. |
| Longest read gap | Longest time between frames delivering fresh samples. Includes display timing. |

A dash means the measurement was unavailable or unreliable. For example, a turn below 8 degrees has no halfway time. Missing states suppress gyro integration and halfway timing. The test cannot measure absolute Bluetooth latency or the filtering applied inside a game.

## Use the live graph

1. Hold the controller level with the buttons facing up. Press and release **SL + SR** (L1 + R1 on a DualSense in sideways Joy-Con mode) or **L + R** on a Pro Controller. This selects that controller, zeros the display and clears its peaks.
2. Slowly raise only the trigger edge. Try to stop on the first green line, hold still for a second and return to level. Note which trace moved, its sign, peak and how steady it was during the hold.
3. Recenter. Repeat by lifting only the right edge. The other trace should dominate. Compare both tests with a real Joy-Con if available. Hold it sideways with its rail facing away, then repeat with its trigger pointing away to compare orientations.
4. Use **+** or **−** to exit. To share a result, take a picture during the hold or immediately after the return. Include the movement direction and which controller you tested.

Blue and orange show the console's X and Y acceleration components as tilt angles relative to your starting position. The green lines are ±15 degrees, with a one-degree target band. **Peak** records the largest absolute angle on each axis. The number after **+** is how far the peak passed 15 degrees. **0.5s range** is the larger of the two peak-to-peak changes over the last half second. Use it to judge stability once you've stopped moving.

The graph covers four seconds and clips at ±30 degrees. The numbers keep the full readings. A rapid push or shake also changes acceleration, so move slowly. The meter measures what the Switch reports. It cannot separate hand movement from sensor error, measure end-to-end latency or reproduce a game's own filtering.

## Build

With devkitA64, libnx and the Switch tools installed, run `make -C motion-check` at the repository root. Run `sh test/joycon/run.sh` for the host checks.
