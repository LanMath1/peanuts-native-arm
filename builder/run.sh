#!/bin/sh
# NXB, the Peanuts Native builder. Steam runs this file as a non-Steam game (Game Mode / gamescope).
cd /var/home/armada/Workspace/peanuts-builder || exit 1
# The software renderer is enough for a UI and avoids GL/driver differences under gamescope.
export SDL_RENDER_DRIVER=software
# Keep the launch's own diagnostics (Steam swallows the app's stderr otherwise).
exec ./nxb "$@" >> nxb-run.log 2>&1
