find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_servidor tst_servidor.cpp)
target_link_libraries(tst_servidor PRIVATE servidorplanta Qt6::Test)
add_test(NAME tst_servidor COMMAND tst_servidor)
