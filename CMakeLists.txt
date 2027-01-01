# AI-generated file.
#
# CMake support is best-effort and is only intended for compatibility with
# existing projects that already use CMake and want to introduce Convergence.
# Meson is the primary build system for this project.

cmake_minimum_required(VERSION 3.24)
project(convergence VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(convergence
    src/io/persistence.cpp
    src/ir/table.cpp
    src/ode/euler.cpp
    src/ode/experiments/order.cpp
    src/ode/solver.cpp
)
add_library(Convergence::convergence ALIAS convergence)

target_compile_features(convergence PUBLIC cxx_std_23)
target_include_directories(convergence
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

set_target_properties(convergence PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(CONVERGENCE_INSTALL
    "Install libconvergence and CMake package files"
    ${PROJECT_IS_TOP_LEVEL}
)

if(CONVERGENCE_INSTALL)
    install(TARGETS convergence
        EXPORT ConvergenceTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(DIRECTORY include/convergence
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )
    install(EXPORT ConvergenceTargets
        NAMESPACE Convergence::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Convergence
    )

    configure_package_config_file(
        cmake/ConvergenceConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/ConvergenceConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Convergence
    )
    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/ConvergenceConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )
    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/ConvergenceConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/ConvergenceConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Convergence
    )
endif()
