# Turns a text file into a C source with a NUL-terminated byte array, so the
# simulator can serve core/web/config_page.html without reading files at run
# time. (The ESP32 build will use ESP-IDF's EMBED_TXTFILES for the same file.)
#
#   cmake -DIN=<file> -DOUT=<file.c> -DNAME=<symbol> -P embed_text.cmake

file(READ "${IN}" _hex HEX)
string(LENGTH "${_hex}" _hex_len)
math(EXPR _len "${_hex_len} / 2")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _bytes "${_hex}")
# Line breaks every 16 bytes keep the generated file readable in a debugger.
string(REGEX REPLACE "((0x[0-9a-f][0-9a-f],){16})" "\\1\n  " _bytes "${_bytes}")

file(WRITE "${OUT}.tmp"
  "/* Generated from ${IN} by embed_text.cmake. Do not edit. */\n"
  "#include <stddef.h>\n"
  "const char ${NAME}[] = {\n  ${_bytes}0x00\n};\n"
  "const size_t ${NAME}_len = ${_len};\n")
execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different "${OUT}.tmp" "${OUT}")
file(REMOVE "${OUT}.tmp")
