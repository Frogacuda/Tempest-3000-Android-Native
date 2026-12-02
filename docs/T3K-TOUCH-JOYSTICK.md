Preview 23: slide joystick touch movement

Enable Back > Controls > Touch movement > Slide joystick.
Slide remains the default. Touch actions (Buttons/Gestures) is independent of movement mode.

Horizontal thumb travel is measured from the point where the direction touch begins, as a fraction of full screen width:
- Within 10%: retains the existing relative-slide response.
- Beyond 10%: smoothly adds continuous movement while held.
- At 25%: the continuous component reaches full analog-stick speed.
Sliding still adds direct rotor movement on top of the continuous component. Releasing stops the held movement. Touch sensitivity continues to adjust sliding gain; full continuous speed follows the native stick maximum.

The new mode uses the rotor path with extra precision in the boosted region, preserving the original calibration for Slide and other rotor inputs. Controller/touch ownership, action gestures and buttons remain supported.

Validation: all seven core suites pass, including the complete travel ramp through the native rotor decoder at Original, 60 and 120 Hz. Controls menu checks pass. Preview 22 state compatibility passes an exact memory comparison. Package signature, ZIP integrity, 16 KiB alignment, native library equality, unchanged shader modules and launcher icons pass. Actual handheld feel remains to be tested.

Install over Preview 22. New saves use archive version 4; existing supported save versions remain readable.
