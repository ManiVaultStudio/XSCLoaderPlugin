# Reject legacy random-access point reads inside this repository's own source.
set(_source_directory "${CMAKE_CURRENT_LIST_DIR}/../src")
if(NOT IS_DIRECTORY "${_source_directory}")
    message(FATAL_ERROR "Plugin source directory is missing: ${_source_directory}")
endif()

file(GLOB_RECURSE _plugin_sources
    "${_source_directory}/*.cpp"
    "${_source_directory}/*.h"
    "${_source_directory}/*.hpp"
)
set(_violations)
foreach(_source_file IN LISTS _plugin_sources)
    file(READ "${_source_file}" _source_contents)
    if(_source_contents MATCHES "getValueAt\\(" OR
       _source_contents MATCHES "extractDataForDimension\\(" OR
       _source_contents MATCHES "extractDataForDimensions\\(" OR
       _source_contents MATCHES "populateDataForDimensions\\(" OR
       _source_contents MATCHES "->populateDataForDimensions\\(")
        list(APPEND _violations "${_source_file}")
    endif()
endforeach()

if(_violations)
    list(JOIN _violations "\n  " _violation_list)
    message(FATAL_ERROR "${PLUGIN_NAME} uses deprecated PointData extraction APIs:\n  ${_violation_list}\\nUse streamed PointData access instead.")
endif()
message(STATUS "${PLUGIN_NAME} uses the streaming point-data access API")
