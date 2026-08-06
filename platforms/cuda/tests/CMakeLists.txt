add_executable(TestCustomCompoundBondPluginCudaForce TestCustomCompoundBondPluginCudaForce.cpp)
target_include_directories(TestCustomCompoundBondPluginCudaForce
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/tests
        ${CMAKE_SOURCE_DIR}/platforms/cuda/include
        ${CMAKE_SOURCE_DIR}/openmmapi/include
        ${OPENMM_INCLUDE_DIR}
        ${OPENMM_REFERENCE_INCLUDE_DIR}
        ${OPENMM_CUDA_INCLUDE_DIR}
        ${OPENMM_COMMON_INCLUDE_DIR}
        ${OPENMM_ASMJIT_INCLUDE_DIR}
        ${CUDAToolkit_INCLUDE_DIRS}
)
target_link_libraries(TestCustomCompoundBondPluginCudaForce
    PRIVATE
        OpenMMCustomCompoundBondCUDA
        ${OPENMM_CUSTOMCOMPOUNDBOND_TARGET}
        ${OPENMM_CUDA_LIBRARY}
        ${OPENMM_LIBRARY}
)
add_test(NAME TestCustomCompoundBondPluginCudaForceSingle COMMAND TestCustomCompoundBondPluginCudaForce single)
if(OPENMM_CUSTOMCOMPOUNDBOND_BUILD_CUDA_DOUBLE_PRECISION_TESTS)
    add_test(NAME TestCustomCompoundBondPluginCudaForceMixed COMMAND TestCustomCompoundBondPluginCudaForce mixed)
    add_test(NAME TestCustomCompoundBondPluginCudaForceDouble COMMAND TestCustomCompoundBondPluginCudaForce double)
endif()
