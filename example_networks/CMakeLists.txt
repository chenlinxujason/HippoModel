# Example networks. They run the SAME optimizer executables as the full model
# (hippomodel_optimize_DG); only the input data are small. This target generates the data.

add_executable(hippomodel_make_example_DG_data DG_small/make_example_DG_data.cpp)
target_link_libraries(hippomodel_make_example_DG_data PRIVATE hippomodel_core)
# Put it next to hippomodel_optimize_DG in the top-level build folder.
get_filename_component(HIPPOMODEL_CARLSIM_LIB_DIR "${CARLSIM_LIBRARY}" DIRECTORY)
set_target_properties(hippomodel_make_example_DG_data PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    BUILD_RPATH   "${HIPPOMODEL_CARLSIM_LIB_DIR}"
    INSTALL_RPATH "${HIPPOMODEL_CARLSIM_LIB_DIR}")
