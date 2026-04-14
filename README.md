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

### Change PCR PID and PCR stream in sync with each other
In mpegtsmux user has two ways to set PCR stream via program map.

One could specify `PCR_1=500` and set PCR PID, or 
or specify `PCR_1=sink_500` and set PCR stream. This leads to 
two different paths the code takes.

In one case PCR was injected to output stream by `tsmux_write_stream_packet`.
In another case PCR was injected to output stream by `tsmux_packet_out`, sometimes recursively.

This was probably unintentional. While both paths work, recursive tsmux_packet_out 
had at least one bug, possibly more. 
 
Fix: when user sets `PCR_1=sink_500`, set PID as well.
When user sets `PCR_1=500`, set PCR stream during stream creation.
This way we always have both PID and stream set.



