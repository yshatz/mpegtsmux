project('flatmpegtsmux', 'c',
        version : '1.26.11',
        meson_version : '>= 1.0',
        default_options : ['warning_level=1', 'buildtype=debugoptimized']
)

cdata = configuration_data()
cdata.set_quoted('VERSION', meson.project_version())
cdata.set_quoted('PACKAGE', 'gst-mpegtsmux')
cdata.set_quoted('GST_LICENSE', 'LGPL')
cdata.set_quoted('GST_PACKAGE_NAME', 'GStreamer MPEG-TS Mux, with broadcast improvements')
cdata.set_quoted('GST_PACKAGE_ORIGIN', 'https://gstreamer.freedesktop.org')

configure_file(output : 'config.h', configuration : cdata)

# Find dependencies
gst_dep = dependency('gstreamer-1.0', version : '>= 1.26')
gstbase_dep = dependency('gstreamer-base-1.0', version : '>= 1.26')
gstaudio_dep = dependency('gstreamer-audio-1.0', version : '>= 1.26')
gstvideo_dep = dependency('gstreamer-video-1.0', version : '>= 1.26')
gstpbutils_dep = dependency('gstreamer-pbutils-1.0', version : '>= 1.26')
gstmpegts_dep = dependency('gstreamer-mpegts-1.0', version : '>= 1.26')
gsttag_dep = dependency('gstreamer-tag-1.0', version : '>= 1.26')

tsmux_sources = [
  'gstmpegtsmuxplugin.c',
  'gstbasetsmux.c',
  'gstbasetsmuxaac.c',
  'gstbasetsmuxopus.c',
  'gstbasetsmuxttxt.c',
  'gstbasetsmuxjpeg2000.c',
  'gstbasetsmuxjpegxs.c',
  'gstmpegtsmux.c',
  'gstatscmux.c',
  'tsmux/tsmux.c',
  'tsmux/tsmuxstream.c',
  'tsmux/tdt-dvb-section.c'
]

tsmux_headers = [
  'gstbasetsmuxopus.h',
  'gstatscmux.h',
  'gstbasetsmuxjpeg2000.h',
  'gstbasetsmuxjpegxs.h',
  'gstmpegtsmux.h',
  'gstbasetsmux.h',
  'gstbasetsmuxaac.h',
  'gstbasetsmuxttxt.h',
]

doc_sources = []
foreach s: tsmux_sources + tsmux_headers
  doc_sources += meson.current_source_dir() / s
endforeach

gstmpegtsmux = library('gstmpegtsmux',
  tsmux_sources,
  c_args : ['-DHAVE_CONFIG_H', '-DGST_USE_UNSTABLE_API'],
  include_directories : include_directories('.', 'tsmux'),
  dependencies : [gst_dep, gstmpegts_dep, gsttag_dep, gstpbutils_dep,
                  gstaudio_dep, gstvideo_dep, gstbase_dep],
  install : true,
  install_dir : join_paths(gst_dep.get_variable('pluginsdir')),
)
