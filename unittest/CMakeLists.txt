# C++ unit tests for the CARLsim optimization code and the large-scale model.
# Enable with: cmake -DHIPPOMODEL_BUILD_UNITTESTS=ON ... ; run with: ctest --output-on-failure
# The integration test (label "integration") builds and runs the small example DG network
# on the CPU (about 16 s on the reference machine); skip it with: ctest -LE integration

find_package(GTest REQUIRED)

get_filename_component(HIPPOMODEL_CARLSIM_LIB_DIR "${CARLSIM_LIBRARY}" DIRECTORY)
# Make sure the tests load the CARLsim build this project was compiled against
# (an LD_LIBRARY_PATH entry for another CARLsim install would otherwise take precedence).
set(HIPPOMODEL_UNITTEST_ENV "LD_LIBRARY_PATH=${HIPPOMODEL_CARLSIM_LIB_DIR}:$ENV{LD_LIBRARY_PATH}")

function(add_hippomodel_unittest target_name)
    add_executable(${target_name} ${ARGN})
    target_include_directories(${target_name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/example_networks/DG_small)
    target_compile_definitions(${target_name} PRIVATE HIPPOMODEL_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_libraries(${target_name} PRIVATE hippomodel_optimization GTest::gtest GTest::gtest_main)
    set_target_properties(${target_name} PROPERTIES
        BUILD_RPATH "${HIPPOMODEL_CARLSIM_LIB_DIR}"
        INSTALL_RPATH "${HIPPOMODEL_CARLSIM_LIB_DIR}")
    add_test(NAME ${target_name} COMMAND ${target_name})
    set_tests_properties(${target_name} PROPERTIES ENVIRONMENT "${HIPPOMODEL_UNITTEST_ENV}")
endfunction()

# Connection lists, optimizer bounds, loss/PSD helpers, configuration, ProgressiveEI and
# the DG connection generator.
add_hippomodel_unittest(hippomodel_unittest_core
    test_connections.cpp
    test_optimization_bounds.cpp
    test_analysis.cpp
    test_runtime_config.cpp
    test_input_coverage.cpp
    test_progressive_ei.cpp
    test_dg_connection_generator.cpp)

# NelderMead_BestEI.h (method 2, Best EI) with the DG settings and with the CA3/CA1 settings.
add_hippomodel_unittest(hippomodel_unittest_nelder_mead_dg test_nelder_mead_dg.cpp)
add_hippomodel_unittest(hippomodel_unittest_nelder_mead_ca test_nelder_mead_ca.cpp)
target_compile_definitions(hippomodel_unittest_nelder_mead_ca PRIVATE HIPPOMODEL_REGION_CA3=1)
# NelderMead_AllEI.h (method 1, All EI: rank round-robin EI).
add_hippomodel_unittest(hippomodel_unittest_nelder_mead_allei test_nelder_mead_allei.cpp)
# NelderMead.h (method 1, All EI; the header the optimizers include) with the same tests.
add_hippomodel_unittest(hippomodel_unittest_nelder_mead test_nelder_mead.cpp)

# End-to-end run of the DG model on the small example data (CPU mode).
add_hippomodel_unittest(hippomodel_unittest_dg_network
    test_dg_network_run.cpp
    ${PROJECT_SOURCE_DIR}/example_networks/DG_small/make_example_DG_data.cpp)
target_compile_definitions(hippomodel_unittest_dg_network PRIVATE HIPPOMODEL_EXAMPLE_DATA_NO_MAIN)
set_tests_properties(hippomodel_unittest_dg_network PROPERTIES LABELS integration TIMEOUT 900)
