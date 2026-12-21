# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles/servidorAGV_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/servidorAGV_autogen.dir/ParseCache.txt"
  "CMakeFiles/servidorplanta_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/servidorplanta_autogen.dir/ParseCache.txt"
  "comun/CMakeFiles/agvcomun_autogen.dir/AutogenUsed.txt"
  "comun/CMakeFiles/agvcomun_autogen.dir/ParseCache.txt"
  "comun/CMakeFiles/agvcomunplugin_autogen.dir/AutogenUsed.txt"
  "comun/CMakeFiles/agvcomunplugin_autogen.dir/ParseCache.txt"
  "comun/CMakeFiles/agvcomunplugin_init_autogen.dir/AutogenUsed.txt"
  "comun/CMakeFiles/agvcomunplugin_init_autogen.dir/ParseCache.txt"
  "comun/agvcomun_autogen"
  "comun/agvcomunplugin_autogen"
  "comun/agvcomunplugin_init_autogen"
  "servidorAGV_autogen"
  "servidorplanta_autogen"
  "tests/CMakeFiles/tst_servidor_autogen.dir/AutogenUsed.txt"
  "tests/CMakeFiles/tst_servidor_autogen.dir/ParseCache.txt"
  "tests/tst_servidor_autogen"
  )
endif()
