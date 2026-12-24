cmake_minimum_required(VERSION 3.22)
project(hippomodel_largescalemodel LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(HIPPOMODEL_ENABLE_CARLSIM "Build CARLsim-based executables" ON)

message(STATUS "Build type = ${CMAKE_BUILD_TYPE}")
message(STATUS "HIPPOMODEL_ENABLE_CARLSIM = ${HIPPOMODEL_ENABLE_CARLSIM}")

if(HIPPOMODEL_ENABLE_CARLSIM)
    find_package(Boost REQUIRED)
    include_directories(${Boost_INCLUDE_DIRS})

    # Local defaults for the lab workstation. Override both roots on another system.
    set(HIPPOMODEL_CARLSIM_PREFIX "/home/song/CARLsim/userconn/carlsim" CACHE PATH
        "Installation prefix of CUDA-enabled userconn CARLsim")
    set(HIPPOMODEL_CARLSIM_SOURCE "/home/song/CARLsim/userconn/CARLsim6" CACHE PATH
        "Matching CARLsim source tree containing tools/spike_generators")
    if(NOT DEFINED carlsim_DIR)
        set(carlsim_DIR "${HIPPOMODEL_CARLSIM_PREFIX}/lib/cmake/carlsim")
    endif()
    set(CARLSIM_LIBRARY "${HIPPOMODEL_CARLSIM_PREFIX}/lib/libcarlsim.so"
        CACHE FILEPATH "Path to libcarlsim.so")
    set(CARLSIM_INCLUDE_DIR "${HIPPOMODEL_CARLSIM_PREFIX}/include"
        CACHE PATH "CARLsim include directory")
    get_filename_component(HIPPOMODEL_CARLSIM_LIB_DIR "${CARLSIM_LIBRARY}" DIRECTORY)

    find_package(carlsim REQUIRED)

    message(STATUS "carlsim_DIR = ${carlsim_DIR}")
    message(STATUS "CARLSIM_LIBRARY = ${CARLSIM_LIBRARY}")
    message(STATUS "CARLSIM_INCLUDE_DIR = ${CARLSIM_INCLUDE_DIR}")
    message(STATUS "CARLSIM_NO_CUDA = ${CARLSIM_NO_CUDA}")

    if(CARLSIM_NO_CUDA)
        message(FATAL_ERROR
            "CARLSIM_NO_CUDA is ON. This would compile hippomodel with -D__NO_CUDA__. "
            "Stop here because this can make large network setup extremely slow.")
    endif()

    find_package(HDF5 REQUIRED)
    find_package(OpenMP REQUIRED)
    find_package(HighFive REQUIRED)

    set(HIPPOMODEL_COMMON_INCLUDE_DIRS
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/include/hippomodel/optimizer
        ${CMAKE_CURRENT_SOURCE_DIR}/include/hippomodel/region/DG
        ${CMAKE_CURRENT_SOURCE_DIR}/include/hippomodel/region/CA3
        ${CMAKE_CURRENT_SOURCE_DIR}/include/hippomodel/region/CA1
        ${CARLSIM_INCLUDE_DIR}
        "${HIPPOMODEL_CARLSIM_SOURCE}/tools/spike_generators"
        "${HIPPOMODEL_CARLSIM_LIB_DIR}"
    )

    set(HIPPOMODEL_COMMON_LIBS
        "${CARLSIM_LIBRARY}"
        "${HIPPOMODEL_CARLSIM_LIB_DIR}/libcarlsim-stopwatch.so"
        "${HIPPOMODEL_CARLSIM_LIB_DIR}/libcarlsim-spike-generators.so"
        hdf5
        z
        HighFive
        OpenMP::OpenMP_CXX
    )

    # NOTE (2026-12-09): Two libraries. hippomodel_core has everything needed to build and run a
    # network (hippomodel_run_<Region> links only this one). hippomodel_optimization adds the
    # optimizer: bounds, losses (evaluators), analysis and logging (hippomodel_optimize_<Region>).
    add_library(hippomodel_core
        src/config/RuntimeConfig.cpp
        src/workflow/WorkflowArgs.cpp
        src/region/DG/DGLoadConnectivity.cpp
        src/region/DG/DGModelSetup.cpp
        src/region/DG/DGConnectionSetup.cpp
        src/region/DG/DGBaselineWeights.cpp
        src/region/CA3/CA3LoadConnectivity.cpp
        src/region/CA3/CA3ModelSetup.cpp
        src/region/CA3/CA3ConnectionSetup.cpp
        src/region/CA3/CA3BaselineWeights.cpp
        src/region/CA1/CA1LoadConnectivity.cpp
        src/region/CA1/CA1ModelSetup.cpp
        src/region/CA1/CA1ConnectionSetup.cpp
        src/region/CA1/CA1BaselineWeights.cpp
        src/io/ConnectivityLoader.cpp
        src/io/ScalingFactors.cpp
        src/io/InputCoverage.cpp  # NEW (2026-12-06): input-length check for all regions
        src/network/ConnectionRecorder.cpp
        src/network/DGConnectionGenerator.cpp
        src/network/DGNetworkBuilder.cpp
        src/network/CA3ConnectionGenerator.cpp
        src/network/CA3NetworkBuilder.cpp
        src/network/CA1ConnectionGenerator.cpp
        src/network/CA1NetworkBuilder.cpp
    )

    add_library(hippomodel_optimization
        src/optimizer/OptimizationBounds.cpp
        src/region/DG/DGOptimizationBounds.cpp
        src/region/CA3/CA3OptimizationBounds.cpp
        src/region/CA1/CA1OptimizationBounds.cpp
        src/analysis/FiringRate.cpp
        src/analysis/Correlation.cpp
        src/analysis/PSD.cpp
        src/loss/DGEvaluator.cpp
        src/loss/CA3Evaluator.cpp
        src/loss/CA1Evaluator.cpp
        src/optimizer/OptimizationLogger.cpp
    )
    target_link_libraries(hippomodel_optimization PUBLIC hippomodel_core)

    target_compile_features(hippomodel_core PUBLIC cxx_std_17)
    target_compile_definitions(hippomodel_core PUBLIC CARLSIM_USERCONN=1)
    target_include_directories(hippomodel_core PUBLIC ${HIPPOMODEL_COMMON_INCLUDE_DIRS})
    target_link_directories(hippomodel_core PUBLIC "${HIPPOMODEL_CARLSIM_LIB_DIR}")
    target_link_libraries(hippomodel_core PUBLIC ${HIPPOMODEL_COMMON_LIBS})
    # NOTE (2026-12-06, library search path)
    # With DT_RUNPATH, LD_LIBRARY_PATH could select a CARLsim build missing setUserConnectivity.
    # Link consumers of hippomodel_core with DT_RPATH so the loader searches all embedded
    # directories, including /usr/local/lib, before LD_LIBRARY_PATH. Existing executables
    # acquire this search order when relinked.
    target_link_options(hippomodel_core INTERFACE "LINKER:--disable-new-dtags")

    function(add_hippomodel_command target_name region_definition library)
        add_executable(${target_name} ${ARGN})
        target_compile_definitions(${target_name} PRIVATE ${region_definition}=1)
        target_link_libraries(${target_name} PRIVATE ${library})
        set_target_properties(${target_name} PROPERTIES
            BUILD_RPATH   "${HIPPOMODEL_CARLSIM_LIB_DIR}"
            INSTALL_RPATH "${HIPPOMODEL_CARLSIM_LIB_DIR}"
        )
    endfunction()

    function(add_hippomodel_optimizer target_name region_definition)
        add_hippomodel_command(${target_name} ${region_definition} hippomodel_optimization
            tools/main_optimize.cpp src/workflow/OptimizeWorkflow.cpp)
    endfunction()

    function(add_hippomodel_runner target_name region_definition)
        add_hippomodel_command(${target_name} ${region_definition} hippomodel_core
            tools/main_run.cpp src/workflow/RunOnlyWorkflow.cpp)
    endfunction()

    add_hippomodel_runner(hippomodel_run_DG  HIPPOMODEL_REGION_DG)
    add_hippomodel_runner(hippomodel_run_CA3 HIPPOMODEL_REGION_CA3)
    add_hippomodel_runner(hippomodel_run_CA1 HIPPOMODEL_REGION_CA1)
    add_hippomodel_optimizer(hippomodel_optimize_DG  HIPPOMODEL_REGION_DG)
    add_hippomodel_optimizer(hippomodel_optimize_CA3 HIPPOMODEL_REGION_CA3)
    add_hippomodel_optimizer(hippomodel_optimize_CA1 HIPPOMODEL_REGION_CA1)

    set_target_properties(hippomodel_core hippomodel_optimization PROPERTIES
        BUILD_RPATH   "${HIPPOMODEL_CARLSIM_LIB_DIR}"
        INSTALL_RPATH "${HIPPOMODEL_CARLSIM_LIB_DIR}"
    )

    # NEW (2026-12-06): Build the example data generator by default. Enable the GoogleTest suite on request.
    option(HIPPOMODEL_BUILD_EXAMPLES "Build the example network data generator (example_networks/)" ON)
    option(HIPPOMODEL_BUILD_UNITTESTS "Build the C++ unit tests (unittest/, needs GoogleTest)" OFF)
    if(HIPPOMODEL_BUILD_EXAMPLES)
        add_subdirectory(example_networks)
    endif()
    if(HIPPOMODEL_BUILD_UNITTESTS)
        enable_testing()
        add_subdirectory(unittest)
    endif()

    set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
endif()
