#----------------------------------------------------------------
# Generated CMake target import file for configuration "Debug".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "podofo::podofo_shared" for configuration "Debug"
set_property(TARGET podofo::podofo_shared APPEND PROPERTY IMPORTED_CONFIGURATIONS DEBUG)
set_target_properties(podofo::podofo_shared PROPERTIES
  IMPORTED_IMPLIB_DEBUG "${_IMPORT_PREFIX}/debug/lib/podofo.lib"
  IMPORTED_LINK_DEPENDENT_LIBRARIES_DEBUG "LibXml2::LibXml2;utf8proc::utf8proc"
  IMPORTED_LOCATION_DEBUG "${_IMPORT_PREFIX}/debug/bin/podofo.dll"
  )

list(APPEND _cmake_import_check_targets podofo::podofo_shared )
list(APPEND _cmake_import_check_files_for_podofo::podofo_shared "${_IMPORT_PREFIX}/debug/lib/podofo.lib" "${_IMPORT_PREFIX}/debug/bin/podofo.dll" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
