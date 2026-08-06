file(GLOB test_files ${CMAKE_CURRENT_SOURCE_DIR}/Test*.py)
foreach(file ${test_files})
    configure_file(${file} ${CMAKE_CURRENT_BINARY_DIR} COPYONLY)
endforeach()

set(CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORMS)
if(OPENMM_CUSTOMCOMPOUNDBOND_BUILD_REFERENCE)
    list(APPEND CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORMS Reference)
endif()
if(OPENMM_CUSTOMCOMPOUNDBOND_BUILD_CPU)
    list(APPEND CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORMS CPU)
endif()
if(OPENMM_CUSTOMCOMPOUNDBOND_BUILD_CUDA)
    list(APPEND CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORMS CUDA)
endif()
if(OPENMM_CUSTOMCOMPOUNDBOND_BUILD_OPENCL)
    list(APPEND CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORMS OpenCL)
endif()
list(JOIN CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORMS "," CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORM_STRING)

add_custom_target(CustomCompoundBondPythonTest DEPENDS ${test_files})
add_dependencies(CustomCompoundBondPythonTest CustomCompoundBondPythonInstall)
if(TARGET OpenMMCustomCompoundBondReference)
    add_dependencies(CustomCompoundBondPythonTest OpenMMCustomCompoundBondReference)
endif()
if(TARGET OpenMMCustomCompoundBondCPU)
    add_dependencies(CustomCompoundBondPythonTest OpenMMCustomCompoundBondCPU)
endif()
if(TARGET OpenMMCustomCompoundBondCUDA)
    add_dependencies(CustomCompoundBondPythonTest OpenMMCustomCompoundBondCUDA)
endif()
if(TARGET OpenMMCustomCompoundBondOpenCL)
    add_dependencies(CustomCompoundBondPythonTest OpenMMCustomCompoundBondOpenCL)
endif()

add_custom_command(
    TARGET CustomCompoundBondPythonTest POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E env
            "CUSTOMCOMPOUNDBOND_PLUGIN_DIR=${CMAKE_BINARY_DIR}"
            "CUSTOMCOMPOUNDBOND_TEST_PLATFORMS=${CUSTOMCOMPOUNDBOND_PYTHON_TEST_PLATFORM_STRING}"
            "DYLD_LIBRARY_PATH=${CMAKE_BINARY_DIR}:${OPENMM_DIR}/lib:${OPENMM_DIR}/lib/plugins:$ENV{DYLD_LIBRARY_PATH}"
            "LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}:${OPENMM_DIR}/lib:${OPENMM_DIR}/lib/plugins:$ENV{LD_LIBRARY_PATH}"
            "${PYTHON_EXECUTABLE}" -m pytest --verbose Test*.py
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)
