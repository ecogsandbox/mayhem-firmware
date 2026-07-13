# Copyright (C) 2023 Bernd Herzog, Kyle Reed
#
# This file is part of PortaPack.
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2, or (at your option)
# any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program; see the file COPYING.  If not, write to
# the Free Software Foundation, Inc., 51 Franklin Street,
# Boston, MA 02110-1301, USA.
#

project(application_test)

enable_language(C CXX ASM)

include(${CHIBIOS_PORTAPACK}/boards/PORTAPACK_APPLICATION/board.cmake)
include(${CHIBIOS_PORTAPACK}/os/hal/platforms/LPC43xx_M0/platform.cmake)
include(${CHIBIOS}/os/hal/hal.cmake)
include(${CHIBIOS_PORTAPACK}/os/ports/GCC/ARMCMx/LPC43xx_M0/port.cmake)
include(${CHIBIOS}/os/kernel/kernel.cmake)
include(${CHIBIOS_PORTAPACK}/os/various/fatfs_bindings/fatfs.cmake)
include(${CHIBIOS}/test/test.cmake)

set(CMAKE_CXX_COMPILER g++)

add_executable(application_test EXCLUDE_FROM_ALL
	${PROJECT_SOURCE_DIR}/main.cpp
	${PROJECT_SOURCE_DIR}/test_basics.cpp
	${PROJECT_SOURCE_DIR}/test_circular_buffer.cpp
	${PROJECT_SOURCE_DIR}/test_convert.cpp
	${PROJECT_SOURCE_DIR}/test_file_reader.cpp
	${PROJECT_SOURCE_DIR}/test_file_wrapper.cpp
	${PROJECT_SOURCE_DIR}/test_freqman_db.cpp
	${PROJECT_SOURCE_DIR}/test_mock_file.cpp
	${PROJECT_SOURCE_DIR}/test_optional.cpp
	${PROJECT_SOURCE_DIR}/test_string_format.cpp
	${PROJECT_SOURCE_DIR}/test_utility.cpp

	${PROJECT_SOURCE_DIR}/../../application/file_reader.cpp
	${PROJECT_SOURCE_DIR}/../../application/freqman_db.cpp
	${PROJECT_SOURCE_DIR}/../../common/utility.cpp
	
	# Dependencies
	${PROJECT_SOURCE_DIR}/../../application/file.cpp
	${PROJECT_SOURCE_DIR}/../../application/file_path.cpp
	${PROJECT_SOURCE_DIR}/../../application/string_format.cpp
	${PROJECT_SOURCE_DIR}/../../application/tone_key.cpp
	${PROJECT_SOURCE_DIR}/linker_stubs.cpp
)

target_include_directories(application_test PRIVATE
	${DOCTESTINC}
	${PROJECT_SOURCE_DIR}/../../application
	${COMMON}
	${PORTINC}
	${KERNINC}
	${TESTINC}
	${HALINC}
	${PLATFORMINC}
	${BOARDINC}
	${CHIBIOS}/os/various
	${FATFSINC}
	${BASEBAND}
)

target_compile_options(application_test PRIVATE
	-std=c++17
	-DLPC43XX
	-DLPC43XX_M0
	-D__NEWLIB__
	-DHACKRF_ONE
	-DTOOLCHAIN_GCC
	-DTOOLCHAIN_GCC_ARM
	-D_RANDOM_TCC=0
	-DVERSION_STRING=\"${VERSION}\"
	${USE_CPPOPT}
	${USE_OPT}
	${CPPWARN}
)

add_test(NAME application_test
    COMMAND application_test
)

# --- Firefly host tests -------------------------------------------------------
# Standalone doctest executable for Firefly's pure logic. The logic sources
# (firmware/application/external/firefly/logic/*) are framework-free — stdlib
# only — so this target needs no PortaPack/LPC includes or defines. Test and
# logic sources are appended here per module in Phase 0 Tasks 0.2-0.5.
add_executable(firefly_test EXCLUDE_FROM_ALL
	${PROJECT_SOURCE_DIR}/firefly_test_main.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_bins.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_presets.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_presets_defaults.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_diff.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_baseline_io.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_sweep.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_locate.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_fpv.cpp
	${PROJECT_SOURCE_DIR}/test_firefly_log.cpp

	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_bins.cpp
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_presets.cpp
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_diff.cpp
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_baseline_io.cpp
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_sweep.cpp
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_locate.cpp
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_fpv.cpp
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic/firefly_log.cpp
)

target_include_directories(firefly_test PRIVATE
	${DOCTESTINC}
	${PROJECT_SOURCE_DIR}/../../application/external/firefly/logic
)

target_compile_options(firefly_test PRIVATE
	-std=c++17
	${CPPWARN}
)

add_test(NAME firefly_test
    COMMAND firefly_test
)
