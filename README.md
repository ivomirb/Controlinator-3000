# Controlinator 3000
CNC handheld pendant for OpenBuilds CONTROL

![The pendant](/assets/images/main.jpg)

## Main features

* Display current status and position
* Switch between machine and work coordinates
* Fast XY jogging with the joystick
* Precise jogging of a single axis with the handwheel
* Safe jog limits in all directions
* Start and control jobs, adjust feeds and speeds on the fly
* Run custom macros
* Probe Z
* Measure tool length
* Extensive configuration settings

## Documentation

How to make it: [/docs/hardware.md](/docs/hardware.md)

How to program it: [/docs/software.md](/docs/software.md)

How to configure it: [/docs/settings.md](/docs/settings.md)

How to use it: [/docs/usage.md](/docs/usage.md)

Tool length probing: [/docs/tool_length.md](/docs/tool_length.md)

Issues and future developments: [/docs/future.md](/docs/future.md)

## Versions

### 2.0 - December 2026
This is a major new version with multiple breaking changes

* Atmega328p is no longer supported because it doesn't have enough memory for the new features
* Nano R4 is the preferred hardware. 4808 and 4809 targets still compile, but are not tested
* The original OpenBuilds is no longer supported. Requires Groove Control v1.1 or later [(Groove Control is the next generation of OpenBuilds)](https://github.com/ivomirb/GrooveControl)

The new features are

* Support for rotary 4th axis
* Smoother joystick movement, especially with the [optional PS5 stick](/ps5_stick/ps5_stick.md)
* More reliable wheel movement

### 1.5 - July 2026
* Added support for Arduino Nano R4
* The joystick can be used on the probing screen to nudge the XY position
* Holding down Z on the jog screen moves up
* NOTE: Requires OpenBuilds v1.0.371 or later

### 1.3 - June 2026
* Few bug fixes
* Job actions (run, pause, stop) are logged to the console
* Improved diagnostics for disconnects and freezes
* Randomize tool probe location to reduce surface wear

### 1.2 - August 2025
* New option to use the probe to measure Z height without changing the work coordinate system
* A watchdog system to detect lockups and automatically restart and reconnect
* Few bug fixes

### 1.1 - July 2023
* Initial public version

## Few videos of the pendant in action
Higher-quality versions of these videos can be viewed near the bottom of the OSHWLab page: https://oshwlab.com/ivo1/controlinator3000

https://github.com/ivomirb/Controlinator-3000/assets/85206280/82b60430-23b6-44c3-90c5-cbde8dea85b0


https://github.com/ivomirb/Controlinator-3000/assets/85206280/08690167-5684-4be5-bea4-8ef6c2ea5f81


https://github.com/ivomirb/Controlinator-3000/assets/85206280/ce256c9c-9cf2-4aa7-af1b-1ccd04ead18f

