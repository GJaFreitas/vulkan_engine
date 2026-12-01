#!/bin/bash

meson compile -C build
cp build/window window.out
cp build/compile_commands.json compile_commands.json
