# Gstreamer mpegtsmux - Veset extensions for broadcast

## License

This project is a fork of [mpegtsmux](https://gitlab.freedesktop.org/gstreamer/gstreamer/-/tree/main/subprojects/gst-plugins-bad/gst/mpegtsmux)
from GStreamer, licensed under [LGPL-2.1-or-later](LICENSE).

Original authors: see copyright notices in source files.

## Authors

Jurijs Satcs (jurijs.satcs@veset.tv)
Veset.tv

## What is this
Over time we in veset.tv had to make a few changes to MPEG TS Muxer, driven by our customers' requests.
Some of these may in future be incorporated to standard gstreamer mpegtsmux, some others probably only make sense for us.

## How to build and use

Build with meson. Directory is standalone, and does not need to be under gstreamer. 

Install over gstreamer plugin, rename or delete the original one to avoid confusion. 
Please note that class names inside both plugins are the same, so you cannot use both in 
the same application. 

## Features

### List of features is going to be here
