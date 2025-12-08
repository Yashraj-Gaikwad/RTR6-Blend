#!/bin/sh

#  build.sh
#  
#
#  Created by Yashraj Gaikwad on 07/12/25.
#

mkdir -p Window.app/Contents/macOS
clang -o Window.app/Contents/MacOS/Window Window.m -framework Foundation -framework Cocoa
