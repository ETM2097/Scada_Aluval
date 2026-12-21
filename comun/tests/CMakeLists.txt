find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_agv tst_agv.cpp)
target_link_libraries(tst_agv PRIVATE agvcomun Qt6::Test)
add_test(NAME tst_agv COMMAND tst_agv)
