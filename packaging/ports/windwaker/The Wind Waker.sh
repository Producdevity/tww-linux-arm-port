#!/bin/bash

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source $controlfolder/control.txt
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/windwaker"
cd "$GAMEDIR"
> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1
# Testers send log.txt; this names the package and device even when the game never starts.
echo "Package $(cat VERSION), $DEVICE_NAME ($DEVICE_CPU, ${DEVICE_RAM} GB), $CFW_NAME $CFW_VERSION, kernel $(uname -r)"

# The first launch builds gamedata/ from the disc image in gamefiles/.
if [ ! -f gamedata/.prepared ]; then
  export PATCHER_FILE="$GAMEDIR/windwaker-prepare"
  export PATCHER_GAME="The Wind Waker"
  export PATCHER_TIME="2 to 5 minutes"
  $ESUDO chmod +x "$PATCHER_FILE"
  source "$controlfolder/utils/patcher.txt"
  # The patcher returns after a failed setup too; the game cannot run without gamedata/.
  if [ ! -f gamedata/.prepared ]; then
    pm_message "Game setup did not finish. See windwaker/setup.log."
    sleep 5
    pm_finish
    exit 1
  fi
fi

# AmberELEC's GO-Super Gamepad mapping (R36S) puts Guide on the right stick button and leaves FN
# unmapped, so the overlay menu cannot open from FN. PortMaster's own entry for the pad maps both;
# SDL keeps the last mapping given for a controller.
if [ "$CFW_NAME" = AmberELEC ] && grep ',GO-Super Gamepad,' <<< "$sdl_controllerconfig" | grep -qv 'rightstick:'; then
  pm_pad=$(grep -m1 ',GO-Super Gamepad,' "$controlfolder/gamecontrollerdb.txt")
  [ -n "$pm_pad" ] && sdl_controllerconfig="$sdl_controllerconfig"$'\n'"$pm_pad"
fi
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"

# A presentation thread gains 14 to 24 % on the Miyoo Flip. On H700 it gains at most 3 % and adds input delay.
[ "$DEVICE_NAME" = "Miyoo Flip" ] && [ "$CFW_NAME" = spruce ] && export TWW_PRESENT_THREAD=1

$ESUDO chmod +x "$GAMEDIR/windwaker.${DEVICE_ARCH}"
mkdir -p saves shadercache

$GPTOKEYB "windwaker.${DEVICE_ARCH}" &
pm_platform_helper "$GAMEDIR/windwaker.${DEVICE_ARCH}"
./windwaker.${DEVICE_ARCH} gamedata saves shadercache

pm_finish
