find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(comparator_test
    core/comparator_test.cpp)

target_link_libraries(comparator_test PRIVATE
    copy-verifier_core
    Qt6::Test)

add_test(NAME comparator_test COMMAND comparator_test)
