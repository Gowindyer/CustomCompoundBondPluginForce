add_executable(TestCustomCompoundBondPluginOpenCLForce TestCustomCompoundBondPluginOpenCLForce.cpp)
target_include_directories(TestCustomCompoundBondPluginOpenCLForce
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/tests
        ${CMAKE_SOURCE_DIR}/platforms/opencl/include
        ${CMAKE_SOURCE_DIR}/openmmapi/include
        ${OPENMM_INCLUDE_DIR}
        ${OPENMM_REFERENCE_INCLUDE_DIR}
        ${OPENMM_OPENCL_INCLUDE_DIR}
        ${OPENMM_COMMON_INCLUDE_DIR}
        ${OPENMM_ASMJIT_INCLUDE_DIR}
        ${OpenCL_INCLUDE_DIRS}
)
target_link_libraries(TestCustomCompoundBondPluginOpenCLForce
    PRIVATE
        OpenMMCustomCompoundBondOpenCL
        ${OPENMM_CUSTOMCOMPOUNDBOND_TARGET}
        ${OPENMM_OPENCL_LIBRARY}
        ${OPENMM_LIBRARY}
        ${OpenCL_LIBRARIES}
)
add_test(NAME TestCustomCompoundBondPluginOpenCLForceSingle COMMAND TestCustomCompoundBondPluginOpenCLForce single)
if(OPENMM_CUSTOMCOMPOUNDBOND_BUILD_OPENCL_DOUBLE_PRECISION_TESTS)
    add_test(NAME TestCustomCompoundBondPluginOpenCLForceMixed COMMAND TestCustomCompoundBondPluginOpenCLForce mixed)
    add_test(NAME TestCustomCompoundBondPluginOpenCLForceDouble COMMAND TestCustomCompoundBondPluginOpenCLForce double)
endif()
