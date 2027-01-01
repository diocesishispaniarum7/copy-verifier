find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(comparator_test
    core/comparator_test.cpp)
target_link_libraries(comparator_test PRIVATE
    copy-verifier_core
    Qt6::Test)
add_test(NAME comparator_test COMMAND comparator_test)

add_executable(resultadosmodelo_test
    core/resultadosmodelo_test.cpp)
target_link_libraries(resultadosmodelo_test PRIVATE
    copy-verifier_core
    Qt6::Test)
add_test(NAME resultadosmodelo_test COMMAND resultadosmodelo_test)

foreach(test_target comparator_test resultadosmodelo_test)
    if(MSVC)
        target_compile_options(${test_target} PRIVATE /W4)
    else()
        target_compile_options(${test_target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()
