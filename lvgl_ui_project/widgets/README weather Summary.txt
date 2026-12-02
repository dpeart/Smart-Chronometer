Weather Summary Panel replacement

Included:
- weather_summary_panel.c
- weather_summary_panel.h
- weather_summary_panel.xml
- weather_summary_panel_xml_parser.c

Geometry:
The panel is bounded by horizontal chords at top_y and bottom_y and by
left/right arcs of the 480x480 dial circle centered at (240,240).
For the intended lower panel, use 240 < top_y < bottom_y < 480.
The bottom chord is then shorter than the top chord.

Suggested starting values:
  top_y = 350
  bottom_y = 430
  outline_width = 2

Integration:
1. Back up the existing four files in widgets/.
2. Replace those four files with these versions.
3. Keep weather_summary_panel_sim_stub.c if your simulator build uses it.
4. Do not replace generated *_gen.c or *_gen.h files.
5. Update the component properties in LVGL Pro. Remove inner_radius,
   outer_radius, start_angle, and end_angle; add top_y and bottom_y.
6. Update the weather_home component instance values in the LVGL Pro editor
   and regenerate the screen/project files. Do not hand-edit generated C.

Compile against your LVGL 9.6.0 project and review build output before use.
