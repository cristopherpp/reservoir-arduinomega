# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "")
  file(REMOVE_RECURSE
  "CMakeFiles/ReservorioInteligente_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/ReservorioInteligente_autogen.dir/ParseCache.txt"
  "ReservorioInteligente_autogen"
  )
endif()
