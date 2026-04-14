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

## Features (newest first)

### Flatten bitrate
This is an option to 'spread' or 'flatten' an elementary stream (usually video).

It is a requirement of many broadcasters that video stream bitrate is constant inside MPEG TS.

Of course, H.264 bitrate is not really constant even in CBR mode. It fluctuates around average
value, overrunning and underrunning by value of VBV buffer.

Standard mpegtsmux keeps PTS or DTS of elementary streams in sync with each other. If
some second has more video data than the next one, this second of muxed stream will
contain more video packets.

Some muxers (for example muxer used by Amazon) instead 'spread' these extra bytes
along the time axis. When a video stream has a lot of data in a given second, its buffers
are delayed and video runs "behind" audio. When it has less data, muxers sends data from the
following second so in this case video runs "ahead of" audio.

Now our muxer also implements this algorithm. Not only it makes broadcasters happier
but it also allows us to live with smaller bitrate overhead for NULL packets.

Of course this can only work if the stream we are flattening fluctuates around some average bitrate,
which is the case with H.264 video streams in CBR mode. It will not work if video stream is not
trying to be CBR, nor is it suitable for sparse streams such as subtitles.

To enable flat mode, set spread-bitrate=TRUE on the sink pad that needs to be flattened.
You also need to set pcr-offset.

You can set pcr-offset for all sink pads, not only for flattened ones. This is the target offset in ms
how far PTS is ahead of PCR. For flattened elementary streams actual offset is going to fluctuate between
0 and 2*pcr-offset. For non-flattened it should stay close to pcr-offset.

For H.264 video streams you should use pcr-offset value equal or slightly higher than VBV buffer size.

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

It was required by 'Flatten bitrate' feature to simplify working with PCR.  

### Allocate buffers from pool

Since mpegtsmux allocates lots of small buffers of the same size
we use buffer pool.

### Support Arib subtitles (ARIB-B24) and Arib data (ARIB-B40) streams

Added two more caps: application/x-arib-subtitles according to ARIB-B24 standard
and application/x-arib-data according to ARIB-B40. We do not actually have
an encoder for this, but we can pass through live streams.

### Send valid JPEG XS descriptor depending on video info

Fill level and sublevel of JPEG XS descriptor as this is required by some receivers.

### Avoid integer overflow when we multiply SCTE interval by 300

Standard mpegtsmux calculates next SCTE NULL send PTS by multiplying SCTE interval by 300.
This causes overflow if NULL interval is greater than 160 seconds.

Fix: we use long multiplication

### Allow multiple SCTE section

Sometimes application needs to send multiple SCTE sections one after the other,
for example SCTE splice and SCTE time event. Standard mpegtsmux can only hold
one section at a time. If application requests to add another one before
the first one is sent, mpegtsmux drops the first one.

Fix: we prepend all sections to a linked list and sends one by one
to avoid losing anything.

### Periodically write TDT

Use property tdt-interval to specify interval in 1/90000s increments
of MPEG TS Time and Date Tables (PID 0x14). Default value is 0 - do not 
send TDT.
