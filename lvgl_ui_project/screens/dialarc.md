Architecture Specification: dial_arclabel Custom Widget for LVGL Pro
1. Purpose

Create a first-class LVGL Pro custom Widget named dial_arclabel that exposes LVGL 9.6's native lv_arclabel functionality inside the LVGL Pro Editor and XML workflow.

The implementation must act as a thin integration layer between:

LVGL Pro Widget system
LVGL Pro XML parser system
LVGL 9.6 native lv_arclabel

The widget must not replace, fork, or reimplement LVGL's curved text rendering. All curved text rendering, glyph layout, measurement, and drawing behavior remain owned by LVGL's native lv_arclabel.

2. Target Environment
Display
480 x 480 circular smartwatch display


The primary use case is rendering curved text around an upper dial arc.

Typical content:

NEW YORK
+4° VS AVG
HUMIDITY
SUNRISE 6:42

Software Stack
LVGL Pro v2.1.2
LVGL v9.6.0


UI is authored in LVGL Pro using XML.

3. Problem Statement

LVGL 9.6 includes a native widget:

lv_arclabel


with associated APIs:

lv_arclabel_create()
lv_arclabel_set_text()
lv_arclabel_set_radius()
lv_arclabel_set_angle_start()
lv_arclabel_set_angle_size()
lv_arclabel_set_dir()
...


However, LVGL Pro v2.1.2 does not expose:

<lv_arclabel>


through its built-in XML schema and widget library.

Direct XML usage therefore causes schema or validation errors.

The objective is to provide a custom LVGL Pro Widget whose visual implementation delegates entirely to the native LVGL lv_arclabel object while integrating cleanly into:

Editor widget palette
XML validation
XML parser generation
Code generation
Preview builds
Exported application builds
4. Architectural Principles
4.1 Native LVGL Ownership

dial_arclabel is not a new curved-text implementation.

Responsibilities of dial_arclabel are limited to:

Widget definition
Widget API exposure
XML exposure
XML attribute translation
Registration
LVGL Pro integration

Responsibilities of lv_arclabel remain:

Rendering
Layout
Arc path calculations
Glyph positioning
Text measurement
Drawing

No rendering logic shall be duplicated.

4.2 No Forking of LVGL

The implementation shall not:

Copy lv_arclabel.c
Copy lv_arclabel.h
Rename LVGL source files
Modify LVGL sources
Introduce substitute rendering code

All functionality must be achieved through documented public APIs.

4.3 Distinct Widget Identity

The LVGL Pro widget name shall be:

dial_arclabel


and not:

lv_arclabel


to avoid:

XML namespace collisions
Widget registration conflicts
Generated symbol conflicts
Future compatibility issues if LVGL Pro eventually ships native support
5. Pre-Implementation Validation

Before implementation begins, verify:

#include "lv_arclabel.h"


is available in:

LVGL Pro preview compilation
Export builds
Runtime build environment

Verify the following APIs exist:

lv_arclabel_create()

lv_arclabel_set_text()

lv_arclabel_set_radius()

lv_arclabel_set_angle_start()

lv_arclabel_set_angle_size()

lv_arclabel_set_dir()

lv_arclabel_set_text_horizontal_align()

lv_arclabel_set_center_offset_x()

lv_arclabel_set_center_offset_y()


If lv_arclabel is not available in the build environment, implementation shall stop and report the constraint rather than attempting to generate an alternative implementation.

6. LVGL Pro Widget Structure

Implementation shall follow LVGL Pro's Widget architecture.

The widget must include:

Widget Definition

A proper widget definition recognized by LVGL Pro.

The widget must:

Appear in the editor
Participate in schema validation
Support autocomplete
Support code generation
Widget API

Expose configurable properties through the widget's API definition.

The API shall contain:

text
radius
start_angle
angle_span
dir
text_align
center_offset_x
center_offset_y


Generated setter functions should be used whenever LVGL Pro's Widget framework provides them.

XML Parser

Create a dedicated parser implementation:

dial_arclabel_xml_parser.c


The parser shall:

Instantiate the widget
Route XML attributes into widget setters
Integrate with LVGL Pro's XML parser framework
7. File Ownership Rules
Generated Files

Examples:

dial_arclabel_gen.h
dial_arclabel_private_gen.h
dial_arclabel_gen.c


These files are owned by LVGL Pro.

Custom logic must not be added.

Custom modifications to generated files are considered invalid.

User-Editable Files

Examples:

dial_arclabel.h

dial_arclabel.c

dial_arclabel_xml_parser.c


Custom implementation shall reside exclusively in user-controlled files.

8. Internal Widget Design

The visual implementation shall delegate directly to LVGL's native object.

Preferred creation path:

lv_obj_t * obj = lv_arclabel_create(parent);


The widget should behave as a thin adapter around the returned object.

The implementation must avoid introducing:

Custom draw callbacks
Custom rendering systems
Custom text layout logic
Duplicate event architectures

unless explicitly required by LVGL Pro's widget framework.

9. Widget API Contract
Supported Properties
Property	Type	LVGL Mappingtext	string	lv_arclabel_set_text()
radius	integer	lv_arclabel_set_radius()
start_angle	integer	lv_arclabel_set_angle_start()
angle_span	integer	lv_arclabel_set_angle_size()
dir	enum	lv_arclabel_set_dir()
text_align	enum	lv_arclabel_set_text_horizontal_align()
center_offset_x	integer	lv_arclabel_set_center_offset_x()
center_offset_y	integer	lv_arclabel_set_center_offset_y()
Direction Values
XML
dir="clockwise"

LVGL
LV_ARCLABEL_DIR_CLOCKWISE

XML
dir="counter_clockwise"

LVGL
LV_ARCLABEL_DIR_COUNTERCLOCKWISE

Alignment Values
XML
text_align="leading"
text_align="center"
text_align="trailing"


shall map to the corresponding LVGL alignment enumeration values.

10. XML Parser Responsibilities

Parser implementation shall follow:

XML
 ↓
Parser
 ↓
Widget API Setter
 ↓
lv_arclabel_*()


rather than calling LVGL APIs directly from XML parsing logic wherever LVGL Pro's Widget API system supports generated setters.

Create Callback

Create the underlying object:

lv_arclabel_create(parent);

Apply Callback

Map custom XML attributes through widget setters and ultimately to native:

lv_arclabel_*


functions.

11. Standard LVGL Attribute Handling

The dial_arclabel parser shall process only custom widget attributes:

text
radius
start_angle
angle_span
dir
text_align
center_offset_x
center_offset_y


All standard LVGL attributes shall continue through LVGL Pro's existing parser path.

Examples include:

x
y
width
height
align
hidden

font
text_color
bg_color

padding
border
opacity
rotation


Reimplementation of standard object/style parsing is prohibited.

12. Unknown Attribute Handling

Unknown attributes shall:

Be delegated to LVGL Pro's standard parser when applicable.
Otherwise be ignored gracefully.

Unknown properties must never cause widget creation failure.

This requirement preserves forward compatibility.

13. Registration Requirements

Register the widget under:

"dial_arclabel"


using LVGL Pro's established widget registration mechanism.

Example:

lv_xml_register_widget(
    "dial_arclabel",
    create_cb,
    apply_cb
);


Actual registration signatures should match existing project conventions.

Integration Requirement

The implementation must inspect existing custom widgets and integrate into the project's existing registration workflow.

Do not introduce:

a second registration system
custom initialization paths
duplicate registration tables
14. Existing Project Inspection Requirements

Before generating code, inspect:

Existing Widgets

Review at least one existing custom widget and mirror:

folder structure
naming conventions
API declarations
parser patterns
registration flow
Generated Files

Review:

*_gen.h
*_gen.c
*_private_gen.h


to understand LVGL Pro generation patterns.

Existing Parsers

Inspect:

*_xml_parser.c


files to follow project conventions.

LVGL Header

Inspect:

lv_arclabel.h


to confirm exact function names, enums, and signatures.

15. Geometry and Rendering Notes

LVGL angle system:

0°   = 3 o'clock
90°  = 6 o'clock
180° = 9 o'clock
270° = 12 o'clock


Angles increase clockwise.

lv_arclabel renders through:

LV_PART_MAIN


which contains both text and arc path behavior.

16. Example XML Usage
City Label
<dial_arclabel
    id="city_label"
    text="NEW YORK"
    radius="175"
    start_angle="220"
    angle_span="70"
    dir="clockwise"
    text_align="center"
    text_font="font_24"
    text_color="#FFFFFF"/>

Weather Deviation
<dial_arclabel
    id="weather_delta"
    text="+4° VS AVG"
    radius="175"
    start_angle="110"
    angle_span="60"
    dir="clockwise"
    text_align="center"/>

17. Validation Workflow

After implementation:

Run LVGL Pro code generation.
Rebuild preview binary.
Export application code.
Verify:
no compilation errors
no duplicate symbols
no registration conflicts
no XML schema issues
no modifications required in generated files
Verify rendering on the 480×480 watch face.
Verify XML authoring support in the editor.
18. Deliverables

The implementation is complete only when all of the following exist:

dial_arclabel widget definition
Widget API definition
User-editable widget implementation
dial_arclabel_xml_parser.c
Widget registration hookup
Editor recognition of <dial_arclabel>
Successful preview compilation
Successful export compilation
Functional curved-text rendering using native lv_arclabel
Final Architectural Summary

dial_arclabel is a first-class LVGL Pro Widget whose visual implementation delegates entirely to LVGL 9.6's native lv_arclabel object. The widget's responsibilities are limited to Widget API exposure, XML parsing, attribute translation, registration, and integration with LVGL Pro's code-generation workflow. All rendering, layout, curvature calculations, and curved-text behavior remain owned by LVGL's native implementation. The solution must use LVGL Pro's standard Widget architecture, generated APIs, XML parser system, and registration mechanisms while avoiding any duplication or modification of LVGL's underlying lv_arclabel source code.