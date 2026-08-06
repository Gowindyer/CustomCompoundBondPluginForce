add_executable(TestSerializeCustomCompoundBondPluginForce TestSerializeCustomCompoundBondPluginForce.cpp)
target_include_directories(TestSerializeCustomCompoundBondPluginForce
    PRIVATE
        ${CMAKE_SOURCE_DIR}/openmmapi/include
        ${CMAKE_SOURCE_DIR}/serialization/include
        ${OPENMM_INCLUDE_DIR}
        ${OPENMM_ASMJIT_INCLUDE_DIR}
)
target_link_libraries(TestSerializeCustomCompoundBondPluginForce
    PRIVATE
        ${OPENMM_CUSTOMCOMPOUNDBOND_TARGET}
        ${OPENMM_LIBRARY}
)
add_test(NAME TestSerializeCustomCompoundBondPluginForce COMMAND TestSerializeCustomCompoundBondPluginForce)
