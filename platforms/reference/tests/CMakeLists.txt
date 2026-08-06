add_executable(TestCustomCompoundBondPluginReferenceForce TestCustomCompoundBondPluginReferenceForce.cpp)
target_include_directories(TestCustomCompoundBondPluginReferenceForce
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/tests
        ${CMAKE_SOURCE_DIR}/platforms/reference/include
        ${CMAKE_SOURCE_DIR}/openmmapi/include
        ${OPENMM_INCLUDE_DIR}
        ${OPENMM_REFERENCE_INCLUDE_DIR}
        ${OPENMM_ASMJIT_INCLUDE_DIR}
)
target_link_libraries(TestCustomCompoundBondPluginReferenceForce
    PRIVATE
        OpenMMCustomCompoundBondReference
        ${OPENMM_CUSTOMCOMPOUNDBOND_TARGET}
        ${OPENMM_LIBRARY}
)
add_test(NAME TestCustomCompoundBondPluginReferenceForce COMMAND TestCustomCompoundBondPluginReferenceForce)
