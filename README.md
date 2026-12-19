# STM32439I-EVAL2_DOOM (port of STM32DISCOVERY_DOOM)
 
A [doomgeneric](https://github.com/ozkl/doomgeneric) port capable of running all of the official doom iwads.

# Hardware requirements

- [STM32439I-EVAL2 ](https://www.st.com/en/evaluation-tools/stm32439i-eval.html) - obsolete
- MB1063 640x480 LCD display
- USB OTG cable (optional)
- USB keyboard (optional)
- Micro SD card formatted as FAT32 containing the WAD files to be played in the root folder

# Controls

Game controls use a combination of the display touch sensor (2-point), the "Joystick", "Tamper/Key" and "Wake up" buttons on the main board, and optionally a USB keyboard plugged into the OTG HS connector via a micro USB male to USB-A female adapter.

This is the control mapping for the touch screen (to be updated):

![](images/touch_controls.png)

The user button is mapping:
- While in a menu, it sends "Key enter"
- While in a game, it sends "Key fire"

# Flashing

> _To be updated before calling this good_

The compiled firmware can be found in the build/ folder, you can use [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) to flash it to the board.

Or, you can download [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html), open this folder as an existing project and flash it that way.

You will also need MicroSD card formatted as FAT32 that containts at least one of the following:
- doom1.wad
- doom.wad
- doom2.wad
- plutonia.wad
- tnt.wad

At the the root file system. Other iwads may work, although they haven't been tested.

Inside Core/Src/main.c, line 158 you can change the priority in which iwad files will be loaded. The precompiled firmware in build/ folder will look for doom.wad

# Status LEDs

![](images/LEDs.jpg)

> _Four on-board status LEDs are utilized to communicate the current state of the controls and the MCU; this information will be updated when I get this rework done._
Two on-board status LEDs are utilized to communicate the current state of the MCU and the DOOM engine. The meaning of them is as follows:
- Green and red LEDs are on: System is initalizing and waiting for USB to be detected
- Green LED is on: System is running
- Red LED is on: System error or DOOM engine error

# Debugging

> _Update when possible_
DOOM engine debug output can be observed from the serial port that the ST-Link chip exposes, the paramaters are 115200/8/1/n.

# Screenshots
> _to be updated_
## Doom
![](images/doom.jpg)

## Doom 2
![](images/doom2.jpg)

## The Plutonia Experiment
![](images/plutonia.jpg)

## TNT: Evilution
![](images/tnt.jpg)
