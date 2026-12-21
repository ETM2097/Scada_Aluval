# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles/appPantallas_AGV_zona_lacado_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/appPantallas_AGV_zona_lacado_autogen.dir/ParseCache.txt"
  "appPantallas_AGV_zona_lacado_autogen"
  "comun/CMakeFiles/agvcomun_autogen.dir/AutogenUsed.txt"
  "comun/CMakeFiles/agvcomun_autogen.dir/ParseCache.txt"
  "comun/CMakeFiles/agvcomunplugin_autogen.dir/AutogenUsed.txt"
  "comun/CMakeFiles/agvcomunplugin_autogen.dir/ParseCache.txt"
  "comun/CMakeFiles/agvcomunplugin_init_autogen.dir/AutogenUsed.txt"
  "comun/CMakeFiles/agvcomunplugin_init_autogen.dir/ParseCache.txt"
  "comun/agvcomun_autogen"
  "comun/agvcomunplugin_autogen"
  "comun/agvcomunplugin_init_autogen"
  )
endif()
