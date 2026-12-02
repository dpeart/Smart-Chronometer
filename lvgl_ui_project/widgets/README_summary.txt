weather_summary_panel - initial LVGL 9.6 implementation

Files:
  weather_summary_panel.h
  weather_summary_panel.c
  weather_summary_panel_xml_parser.c
  weather_summary_panel_sim_stub.c
  weather_summary_panel.xml

Geometry:
  Logical coordinate area: 480 x 480
  Center: (240, 240)
  Default inner radius: 190
  Default outer radius: 222
  Default angular span: 44 to 136 degrees
  Fill: #F4EEE2
  Outline: #C9BEA7

The drawing uses concentric arcs sampled into 48 segments. Each segment is
filled with two LVGL triangles. Both arcs and the radial ends are outlined.

The widget is background-only. Keep the four summary labels as separate
ordinary LVGL labels, layered above this object.

For the Windows Simulator, compile weather_summary_panel.c and
weather_summary_panel_sim_stub.c, and do not compile
weather_summary_panel_xml_parser.c (same arrangement used for dial_arclabel).

For LVGL Pro Preview, compile weather_summary_panel.c and
weather_summary_panel_xml_parser.c, and do not compile the simulator stub.

This is an initial integration version. Build errors and visual feedback from
the user's LVGL Pro Preview and Windows Simulator are expected to guide the
next iteration.
