
# Keep the XML parser available to non-Windows builds.
# The Windows Simulator uses generated C code and does not need
# the LVGL XML runtime.

if(WIN32)
    # The simulator builds screens from generated C instead of the XML runtime.
    set_source_files_properties(
        ${CMAKE_CURRENT_LIST_DIR}/widgets/dial_arclabel_xml_parser.c
        ${CMAKE_CURRENT_LIST_DIR}/widgets/weather_summary_panel_xml_parser.c
        PROPERTIES HEADER_FILE_ONLY TRUE
    )

    # Generated simulator code uses native C widgets and only needs parser stubs.
    list(APPEND LV_EDITOR_PROJECT_SOURCES
        ${CMAKE_CURRENT_LIST_DIR}/widgets/dial_arclabel_sim_stub.c
        ${CMAKE_CURRENT_LIST_DIR}/widgets/weather_summary_panel_sim_stub.c
    )
else()
    list(APPEND LV_EDITOR_PROJECT_SOURCES
        ${CMAKE_CURRENT_LIST_DIR}/widgets/weather_summary_panel_xml_parser.c
    )
endif()
