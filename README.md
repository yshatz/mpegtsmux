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

### Periodically write TDT

Use property tdt-interval to specify interval in 1/90000s increments
of MPEG TS Time and Date Tables (PID 0x14). Default value is 0 - do not 
send TDT.

### Allow multiple SCTE section

Sometimes application needs to send multiple SCTE sections one after the other,
for example SCTE splice and SCTE time event. Standard mpegtsmux can only hold
one section at a time. If application requests to add another one before
the first one is sent, mpegtsmux drops the first one.

Fix: we prepend all sections to a linked list and sends one by one
to avoid losing anything.

### Avoid integer overflow when we multiply SCTE interval by 300

Standard mpegtsmux calculates next SCTE NULL send PTS by multiplying SCTE interval by 300.
This causes overflow if NULL interval is greater than 160 seconds. 

Fix: we use long multiplication

### Send valid JPEG XS descriptor depending on video info

Fill level and sublevel of JPEG XS descriptor as this is required by some receivers.

### Support Arib subtitles (ARIB-B24) and Arib data (ARIB-B40) streams

Added two more caps: application/x-arib-subtitles according to ARIB-B24 standard
and application/x-arib-data according to ARIB-B40. We do not actually have 
an encoder for this, but we can pass through live streams.

### Allocate buffers from pool

Since mpegtsmux allocates lots of small buffers of the same size 
we use buffer pool. 
