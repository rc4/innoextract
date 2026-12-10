
# Copyright (C) 2011-2019 Daniel Scharrer
# Copyright (C) 2026 rc4 (adapted from FindLZMA.cmake for libzstd)
#
# This software is provided 'as-is', without any express or implied
# warranty.  In no event will the author(s) be held liable for any damages
# arising from the use of this software.
#
# Permission is granted to anyone to use this software for any purpose,
# including commercial applications, and to alter it and redistribute it
# freely, subject to the following restrictions:
#
# 1. The origin of this software must not be misrepresented; you must not
#    claim that you wrote the original software. If you use this software
#    in a product, an acknowledgment in the product documentation would be
#    appreciated but is not required.
# 2. Altered source versions must be plainly marked as such, and must not be
#    misrepresented as being the original software.
# 3. This notice may not be removed or altered from any source distribution.

# Try to find the Zstandard library and include path for zstd.h.
# Once done this will define
#
# ZSTD_FOUND
# ZSTD_INCLUDE_DIR   Where to find zstd.h
# ZSTD_LIBRARIES     The libzstd library
# ZSTD_DEFINITIONS   Definitions to use when compiling code that uses libzstd
#
# The following additional options can be defined before the find_package() call:
# Zstd_USE_STATIC_LIBS  Statically link against libzstd (default: OFF)

if(UNIX)
	find_package(PkgConfig QUIET)
	pkg_check_modules(_PC_ZSTD libzstd)
endif()

include(UseStaticLibs)

foreach(static IN ITEMS 1 0)
	
	if(static)
		use_static_libs(Zstd _PC_ZSTD)
	endif()
	
	find_path(ZSTD_INCLUDE_DIR zstd.h
		HINTS
			${_PC_ZSTD_INCLUDE_DIRS}
		DOC "The directory where zstd.h resides"
	)
	mark_as_advanced(ZSTD_INCLUDE_DIR)
	
	# Prefer libraries in the same prefix as the include files
	set(ZSTD_BASE_DIR)
	if(ZSTD_INCLUDE_DIR)
		string(REGEX REPLACE "(.*)/include/?" "\\1" ZSTD_BASE_DIR ${ZSTD_INCLUDE_DIR})
	endif()
	
	find_library(ZSTD_LIBRARY zstd libzstd
		PATHS
			${_PC_ZSTD_LIBRARY_DIRS}
			"${ZSTD_BASE_DIR}/lib"
		DOC "The Zstandard library"
	)
	mark_as_advanced(ZSTD_LIBRARY)
	
	if(static)
		use_static_libs_restore()
	endif()
	
	if(ZSTD_LIBRARY OR STRICT_USE)
		break()
	endif()
	
endforeach()

set(ZSTD_DEFINITIONS)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Zstd DEFAULT_MSG ZSTD_LIBRARY ZSTD_INCLUDE_DIR)

if(ZSTD_FOUND)
	set(ZSTD_LIBRARIES ${ZSTD_LIBRARY})
endif(ZSTD_FOUND)
