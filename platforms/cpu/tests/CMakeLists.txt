add_executable(TestCustomCompoundBondPluginCpuForce TestCustomCompoundBondPluginCpuForce.cpp)
target_include_directories(TestCustomCompoundBondPluginCpuForce
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/tests
        ${CMAKE_SOURCE_DIR}/platforms/cpu/src
        ${CMAKE_SOURCE_DIR}/openmmapi/include
        ${OPENMM_INCLUDE_DIR}
        ${OPENMM_REFERENCE_INCLUDE_DIR}
        ${OPENMM_CPU_INCLUDE_DIR}
        ${OPENMM_ASMJIT_INCLUDE_DIR}
)
target_link_libraries(TestCustomCompoundBondPluginCpuForce
    PRIVATE
        OpenMMCustomCompoundBondCPU
        ${OPENMM_CUSTOMCOMPOUNDBOND_TARGET}
        ${OPENMM_CPU_LIBRARY}
        ${OPENMM_LIBRARY}
)
add_test(NAME TestCustomCompoundBondPluginCpuForce COMMAND TestCustomCompoundBondPluginCpuForce single)
