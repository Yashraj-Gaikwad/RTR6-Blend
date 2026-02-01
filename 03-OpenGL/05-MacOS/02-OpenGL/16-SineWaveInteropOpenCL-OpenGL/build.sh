#!/bin/sh

#  build.sh
#
#
#  Created by Yashraj Gaikwad on 07/12/25.
#

mkdir -p OGL.app/Contents/MacOS
clang++ -Wno-deprecated-declarations -o OGL.app/Contents/MacOS/OGL OGL.mm -framework Foundation -framework Cocoa -framework QuartzCore -framework OpenGL -framework OpenCL
open OGL.app
