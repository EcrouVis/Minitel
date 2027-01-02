cmake_minimum_required(VERSION 3.23)
cmake_policy(SET CMP0207 NEW)#path separator
cmake_policy(SET CMP0135 NEW)#FetchContent timestamp
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

set(CMAKE_COLOR_DIAGNOSTICS On)
set(CMAKE_COLOR_MAKEFILE On)
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake;${CMAKE_MODULE_PATH}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED On)
set(CMAKE_CXX_EXTENSIONS On)
#TODO: works with gcc and clang but not msvc
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED On)
set(CMAKE_C_EXTENSIONS On)

project(M12 VERSION 0.2.2.0 LANGUAGES CXX C)

include(FetchContent)
include(GNUInstallDirs)


if(CMAKE_BUILD_TYPE_INITIALIZED_TO_DEFAULT)
	set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()





#Configuration
option(USE_TLS "Use TLS for secure websockets" On)
option(USE_OPEN_SSL "Use OpenSSL" Off)
option(USE_LIBRE_SSL "Use LibreSSL" Off)
option(USE_MBED_TLS "Use MbedTLS" Off)
if (USE_MBED_TLS)
	option(USE_EXISTING_MBED_TLS_LIB "Use existing MbedTLS library" Off)
endif()
option(USE_EXISTING_IXWEBSOCKET_LIB "Use existing IXWebSocket library" Off)
if (NOT USE_EXISTING_IXWEBSOCKET_LIB)
	set(CACHE{IXWEBSOCKET_TAG} TYPE STRING HELP "Version tag to use for IXWebsocket" VALUE "master")
endif()
option(USE_EXISTING_GLFW_LIB "Use existing GLFW library" Off)
if (NOT USE_EXISTING_GLFW_LIB)
	set(CACHE{GLFW_TAG} TYPE STRING HELP "Version tag to use for GLFW" VALUE "master")
endif()

if (LINUX)
	option(APPIMAGE_BUILD "Build for an AppImage" On)
	option(APPIMAGE_INCLUDE_SHARED_LIBS "Include shared libraries for the Appimage (C, C++ and OpenSSL)" Off)
endif()
if (WIN32)
	option(PORTABLE_BUILD "Build a portable executable" On)
	option(USE_WINMAIN "Use WinMain instead of main for program entry point - disable stdout" On)
	set(CACHE{WINDOWS_VERSION} TYPE STRING HELP "Windows version (Windows 7 by default)" VALUE "0x0601")
endif()

option(FORCE_STATIC_LINKING "Force static linking with C, C++ and thread libraries (do not use with libc on linux)" Off)
set(CACHE{COMPILER_RUNTIME_LIB_DIR} TYPE STRING HELP "Additional path where to search for compiler specific runtime libraries" VALUE)
set(CACHE{CPU_ARCHITECTURE} TYPE STRING HELP "The CPU architecture (see https://gcc.gnu.org/onlinedocs/gcc/x86-Options.html)" VALUE "x86-64")

set(CACHE{PROJECT_NAME_SUFFIX} TYPE STRING HELP "Project name package suffix" VALUE)

option(USE_DECOMP_TOOLS "Whether to compile with tools to help decompile the ROM" Off)
option(DEBUG_TS9347 "Whether to print TS9347 operations to stdout" Off)
option(DEBUG_80C32 "Whether to print 80C32 instructions to stdout when manually stepping the instructions" Off)



add_compile_definitions(
	$<$<CONFIG:Debug>:_GLIBCXX_DEBUG>
	$<$<CONFIG:Debug>:_GLIBCXX_DEBUG_PEDANTIC>
	$<$<CONFIG:RelWithDebInfo>:_GLIBCXX_DEBUG>
	$<$<CONFIG:RelWithDebInfo>:_GLIBCXX_DEBUG_PEDANTIC>
)
if (WIN32)
	add_compile_definitions(
		"WINVER=${WINDOWS_VERSION}"
		"_WIN32_WINNT=${WINDOWS_VERSION}"
	)
endif()
if (FORCE_STATIC_LINKING)
	add_link_options(-static)#could be used as a compiler specific runtime library not found workaround on windows
endif()
add_compile_options("-march=${CPU_ARCHITECTURE}")





if (WIN32 AND USE_WINMAIN)
	add_executable(m12 WIN32)
else()
	add_executable(m12)
endif()
set_target_properties(m12 PROPERTIES OUTPUT_NAME "${CMAKE_PROJECT_NAME}")
add_library(miniaudio STATIC)
add_library(cjson STATIC)
add_library(glloader STATIC)
add_library(imgui STATIC)





set(OPT_LIB )
set(OPT_DEF )
set(OPT_OPT )





if (USE_DECOMP_TOOLS)
	list(APPEND 
		OPT_DEF
			M12_USE_DECOMP_TOOLS
	)
endif()

if (DEBUG_TS9347)
	list(APPEND 
		OPT_DEF
			M12_DEBUG_TS9347
	)
endif()

if (DEBUG_80C32)
	list(APPEND 
		OPT_DEF
			M12_DEBUG_80C32
	)
endif()

if (LINUX AND APPIMAGE_BUILD)
	list(APPEND 
		OPT_DEF
			M12_APPIMAGE
	)
endif()

if (WIN32 AND NOT PORTABLE_BUILD)
	list(APPEND 
		OPT_DEF
			M12_INSTALLED
	)
endif()

#get libs

#copied from IXWebsocket
if (USE_TLS)
	list(APPEND 
			OPT_DEF
				M12_USE_TLS
		)
    if (WIN32)
      if (NOT USE_OPEN_SSL AND NOT USE_LIBRE_SSL) # unless we want something else
        set(USE_MBED_TLS ON)
      endif()
    else() # default to OpenSSL on all other platforms
      if (NOT USE_MBED_TLS AND NOT USE_LIBRE_SSL) # Unless mbedtls or libressl is requested
        set(USE_OPEN_SSL ON)
      endif()
    endif()

    if (USE_MBED_TLS)
		if (USE_EXISTING_MBED_TLS_LIB)
			if (CMAKE_HOST_WIN32)
				set(CACHE{MbedTLS_ROOT_DIR} TYPE PATH HELP "Install path of MbedTLS" VALUE "C:/Program Files (x86)/Mbed TLS")
				set(MbedTLS_DIR "${MbedTLS_ROOT_DIR}/lib/cmake/MbedTLS/")
			endif()
			find_package(MbedTLS REQUIRED)
		else()
			set(ENABLE_PROGRAMS Off)
			set(ENABLE_TESTING Off)
			set(MBEDTLS_AS_SUBPROJECT On)
			FetchContent_Declare(MbedTLS
				URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-4.2.0/mbedtls-4.2.0.tar.bz2
				URL_HASH SHA256=2bed9d713b4668f76553b097e72b8aa30bc8f112a940d7ae228d524bbde6ffea
				EXCLUDE_FROM_ALL
			)
			FetchContent_MakeAvailable(MbedTLS)
		endif()
		get_target_property(MBEDTLS_INCLUDE_DIRS MbedTLS::mbedtls INTERFACE_INCLUDE_DIRECTORIES)
		find_path(MBEDTLS_VERSION_GREATER_THAN_3 mbedtls/build_info.h PATHS ${MBEDTLS_INCLUDE_DIRS})
		get_target_property(MBEDTLS_LIBRARY MbedTLS::mbedtls INTERFACE_LINK_LIBRARIES)
		get_target_property(MBEDX509_LIBRARY MbedTLS::mbedx509 INTERFACE_LINK_LIBRARIES)
		get_target_property(MBEDCRYPTO_LIBRARY tfpsacrypto INTERFACE_LINK_LIBRARIES)
		list(APPEND 
			OPT_LIB 
				MbedTLS::mbedtls
				MbedTLS::mbedx509
				tfpsacrypto
		)
		list(APPEND 
			OPT_DEF
				M12_USE_MBEDTLS
		)
    elseif (USE_OPEN_SSL)
		if (CMAKE_HOST_WIN32)
			set(CACHE{OPENSSL_ROOT_DIR} TYPE PATH HELP "Install path of OpenSSL" VALUE "C:/Program Files (x86)/OpenSSL")
		endif()
		find_package(OpenSSL REQUIRED)
		list(APPEND 
			OPT_LIB
				OpenSSL::SSL
				OpenSSL::Crypto
		)
		list(APPEND 
			OPT_DEF
				M12_USE_OPENSSL
		)
	elseif (USE_LIBRE_SSL)
		if (CMAKE_HOST_WIN32)
			set(CACHE{LIBRESSL_ROOT_DIR} TYPE PATH HELP "Install path of LibreSSL" VALUE "C:/Program Files (x86)/LibreSSL")
		endif()
		find_package(LibreSSL REQUIRED)
		list(APPEND 
			OPT_LIB 
				LibreSSL::TLS
				LibreSSL::SSL
				LibreSSL::Crypto
		)
		list(APPEND 
			OPT_DEF
				M12_USE_LIBRESSL
		)
    else()
        message(FATAL_ERROR "TLS Configuration error: unknown backend")
    endif()
endif()



if (USE_EXISTING_IXWEBSOCKET_LIB)
	if (CMAKE_HOST_WIN32)
		set(CACHE{IXWEBSOCKET_ROOT_DIR} TYPE PATH HELP "Install path of IXWebSocket (compiled with USE_ZLIB=0, USE_TLS=1 if compiled with wss support and the same TLS library)" VALUE "C:/Program Files (x86)/ixwebsocket")
	endif()
	find_package(IXWebSocket REQUIRED)
else()
	set(USE_ZLIB 0)
	#set(USE_TLS 1)
	#set(USE_LIBRE_SSL 1)
	set(USE_TEST 0)
	set(BUILD_SHARED_LIBS Off)
	set(IXWEBSOCKET_INSTALL Off)
	FetchContent_Declare(
		IXWebSocket
		GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
		GIT_TAG ${IXWEBSOCKET_TAG}
	)
	#GIT_TAG -> master to use MbedTLS under windows (v12.0.1 does not work)
	FetchContent_MakeAvailable(IXWebSocket)
endif()

if (USE_EXISTING_GLFW_LIB)
	if (CMAKE_HOST_WIN32)
		set(CACHE{GLFW3_ROOT_DIR} TYPE PATH HELP "Install path of Glfw3" VALUE "C:/Program Files (x86)/GLFW")
	endif()
	find_package(Glfw3 REQUIRED)
else()
	set(GLFW_LIBRARY_TYPE STATIC)
	set(GLFW_BUILD_EXAMPLES Off)
	set(GLFW_BUILD_TESTS Off)
	set(GLFW_BUILD_DOCS Off)
	FetchContent_Declare(Glfw3
		GIT_REPOSITORY https://github.com/glfw/glfw.git
		GIT_TAG ${GLFW_TAG}
		EXCLUDE_FROM_ALL
	)
	FetchContent_MakeAvailable(Glfw3)
endif()



if (WIN32)
	configure_file(src/desktop/app.rc.in src/desktop/app.rc)#cleaner that way if built in source
	file(COPY_FILE src/icon/M12_icon_square.ico "${CMAKE_CURRENT_BINARY_DIR}/src/desktop/M12_icon_square.ico")#preferred compared to generating the file path to the icon in app.rc because of string encoding of .rc files
	file(COPY_FILE src/desktop/M12.manifest "${CMAKE_CURRENT_BINARY_DIR}/src/desktop/M12.manifest")
	
	enable_language(RC)
	
	add_library(wicon OBJECT)
	set_target_properties(wicon PROPERTIES LINKER_LANGUAGE CXX)
	target_sources(wicon
		PRIVATE
			"${CMAKE_CURRENT_BINARY_DIR}/src/desktop/app.rc"
	)
	
	list(APPEND 
		OPT_LIB 
			wicon
			
			dwmapi
	)
elseif(LINUX)
	configure_file(src/desktop/app.appimage.desktop.in "src/desktop/${CMAKE_PROJECT_NAME}.desktop")
endif()





if (WIN32)
	list(APPEND 
		OPT_LIB
			crypt32
			bcrypt
			gdi32
			Ws2_32
	)
endif()




target_compile_options(miniaudio PRIVATE ${OPT_OPT})

target_compile_definitions(miniaudio
	PRIVATE
		MA_NO_DECODING
		MA_NO_ENCODING
		MA_NO_RESOURCE_MANAGER
		MA_NO_NODE_GRAPH
)

target_sources(miniaudio
	PRIVATE
		src/miniaudio/miniaudio.c
	
	PUBLIC
	FILE_SET HEADERS
	BASE_DIRS
		include/miniaudio
	FILES
		include/miniaudio/miniaudio.h
)



target_compile_definitions(cjson
	PRIVATE
		CJSON_HIDE_SYMBOLS
)

target_sources(cjson
	PRIVATE
		src/cJSON/cJSON.c
	
	PUBLIC
	FILE_SET HEADERS
	BASE_DIRS
		include/cJSON
	FILES
		include/cJSON/cJSON.h
)




target_sources(glloader
	PRIVATE
		src/glad/glad.c
	
	PUBLIC
	FILE_SET HEADERS
	BASE_DIRS
		include
	FILES
		include/glad/glad.h
		
		include/KHR/khrplatform.h
)



target_link_libraries(imgui
	PRIVATE
		glfw
)

target_compile_definitions(imgui
	PRIVATE
		$<$<CONFIG:Release>:IMGUI_DISABLE_OBSOLETE_FUNCTIONS>
		$<$<CONFIG:Release>:IMGUI_DISABLE_DEBUG_TOOLS>
		$<$<CONFIG:Release>:IMGUI_DISABLE_DEMO_WINDOWS>
)

target_sources(imgui
	PRIVATE
		src/imgui/imgui.cpp
		src/imgui/imgui_demo.cpp#not needed
		src/imgui/imgui_draw.cpp
		src/imgui/imgui_tables.cpp
		src/imgui/imgui_widgets.cpp
		src/imgui/backends/imgui_impl_glfw.cpp
		src/imgui/backends/imgui_impl_opengl3.cpp
	
	PUBLIC
	FILE_SET HEADERS
	BASE_DIRS
		include/imgui
	FILES
		include/imgui/imconfig.h
		include/imgui/imgui.h
		include/imgui/imgui_impl_glfw.h
		include/imgui/imgui_impl_opengl3.h
		include/imgui/imgui_impl_opengl3_loader.h
		include/imgui/imgui_internal.h
		include/imgui/imstb_rectpack.h
		include/imgui/imstb_textedit.h
		include/imgui/imstb_truetype.h
)



target_compile_options(m12 PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -Wno-missing-field-initializers $<$<CONFIG:Release>:-flto> ${OPT_OPT})

target_link_libraries(m12
	PRIVATE
		miniaudio
		cjson
		glloader
		imgui
		ixwebsocket
		glfw
		
		m
		stdc++
		pthread
		
		${OPT_LIB}
)

target_compile_definitions(m12
	PRIVATE
		M12_VERSION="${CMAKE_PROJECT_VERSION}"
		M12_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
		M12_VERSION_MINOR=${PROJECT_VERSION_MINOR}
		M12_VERSION_PATCH=${PROJECT_VERSION_PATCH}
		M12_VERSION_TWEAK=${PROJECT_VERSION_TWEAK}
		
		M12_USE_GITHUB_REPO
		
		${OPT_DEF}
)

target_sources(m12
	PRIVATE
		src/main.cpp
		
		src/main_video.cpp
		
		src/desktop/data_path.cpp
		src/desktop/window_creation.cpp
		src/desktop/check_update.cpp
		
		src/main_circuit.cpp
		
		src/encoding.cpp
		src/thread_messaging.cpp
		src/desktop/thread_affinity.cpp
		
		src/circuit/80C32/80C32.cpp
		src/circuit/CPLD/MBSL_4000FH5_5.cpp
		src/circuit/ROM_256k/ROM_256k.cpp
		src/circuit/SRAM_64k/SRAM_64k.cpp
		src/circuit/TS9347/TS9347.cpp
	
	PUBLIC
	FILE_SET HEADERS
	BASE_DIRS
		include
	FILES
		include/desktop/data_path.h
		include/desktop/thread_affinity.h
		include/desktop/window_creation.h
		include/desktop/check_update.h
		
		include/GlobalState.h
		include/Parameters.h
		include/license.h
		include/m12_threads.h
		include/thread_messaging.h
		
		include/encoding.h
		include/FontAwesomeIcon.h
		include/video/FileSelector.h
		include/video/UpdateChecker.h
		include/video/MemoryWindow.h
		include/video/AboutM12.h
		include/UIStyleColors.h
		
		include/circuit/clocks.h
		include/circuit/80C32.h
		include/circuit/CPLD.h
		include/circuit/Keyboard.h
		include/circuit/Latch.h
		include/circuit/ROM_256k.h
		include/circuit/SRAM_64k.h
		include/circuit/TS7514.h
		include/circuit/TS9347.h
		include/circuit/WatchdogTimer.h
		include/circuit/PhoneLine.h
		include/circuit/PhoneLineWirring.h
		include/circuit/BuzzerFilter.h
		include/circuit/DIN5/MinitelNetwork.h
		include/circuit/DIN5/vdt.h
		include/circuit/RTC/RTCNetwork.h
		
		include/circuit/debug/dbg_80C32.h
		include/circuit/debug/dbg_TS9347.h
		include/circuit/debug/decomp_m12_rom.h
		include/circuit/debug/IOLogger.h
		
		include/circuit/AudioInterface.h
		include/circuit/VideoInterface.h
		include/circuit/MemoryManagerInterface.h
		
		include/modules/MinitelNetworkModules.h
		include/modules/RTCNetworkModules.h
		
		include/io/CRTRenderer.h
		include/io/KeyboardIndicator.h
		include/io/KeyboardInput.h
		include/io/NotificationServer.h
		include/io/AudioIO.h
		include/io/CharsetSelector.h
		include/io/ROMSelector.h
		include/io/RAMSelector.h
		include/io/RTCConfig.h
		
		include/icon/M12_icon_square.png.h
		
		include/stb/stb_image.h
		include/stb/stb_image_write.h
		
		include/glad/glad.h
		
		include/imgui/imgui.h
		include/imgui/imgui_impl_glfw.h
		include/imgui/imgui_impl_opengl3.h
		
		include/compiler/macros.h
)





if(WIN32)
	install(IMPORTED_RUNTIME_ARTIFACTS m12 
		RUNTIME_DEPENDENCY_SET _dependency_set 
		DESTINATION "/"
	)
	#TODO: rewrite more flexible (if mingw we could use: gcc -print-file-name=libwinpthread-1.dll to have the full path)
	#TODO: rewrite for cross compiling
	install(
		RUNTIME_DEPENDENCY_SET _dependency_set
		DIRECTORIES "${COMPILER_RUNTIME_LIB_DIR}"
		PRE_EXCLUDE_REGEXES "api-ms-" "ext-ms-"
		POST_EXCLUDE_REGEXES  ".*system32/.*\\.dll" ".*SysWOW64/.*\\.dll"
		UNRESOLVED_DEPENDENCIES_VAR UNRES
		RUNTIME DESTINATION "/"
	)
	install(CODE [[
		foreach(UR ${UNRES})
			message(WARNING "${UR} dependency not resolved !")
		endforeach()
	]])
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/circuit/TS9347/TS9347_Texture_Character_Set.bmp"
		DESTINATION "data/ressources"
	)
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/circuit/ROM_256k/Bz6.rom"
		DESTINATION "data/rom"
	)
	
	set(CPACK_GENERATOR ZIP NSIS)
	
	#NSIS specific
	set(CPACK_NSIS_INSTALLED_ICON_NAME "${CMAKE_PROJECT_NAME}.exe")
	set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
	set(CPACK_PACKAGE_INSTALL_DIRECTORY "${CMAKE_PROJECT_NAME}")
	list(APPEND CPACK_NSIS_CREATE_ICONS_EXTRA "\
CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\${CMAKE_PROJECT_NAME}.lnk' '$INSTDIR\\\\${CMAKE_PROJECT_NAME}.exe'\n\
CreateShortCut '$DESKTOP\\\\${CMAKE_PROJECT_NAME}.lnk' '$INSTDIR\\\\${CMAKE_PROJECT_NAME}.exe'\
	")
	list(APPEND CPACK_NSIS_DELETE_ICONS_EXTRA "\
Delete '$SMPROGRAMS\\\\$START_MENU\\\\${CMAKE_PROJECT_NAME}.lnk'\n\
Delete '$DESKTOP\\\\${CMAKE_PROJECT_NAME}.lnk'\
	")
elseif(LINUX)
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/icon/M12_icon_square.svg"
		DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
		RENAME "${CMAKE_PROJECT_NAME}.svg"
	)
	install(FILES "${CMAKE_CURRENT_BINARY_DIR}/src/desktop/${CMAKE_PROJECT_NAME}.desktop"
		DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
	)
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/desktop/${CMAKE_PROJECT_NAME}.appdata.xml"
		DESTINATION "${CMAKE_INSTALL_DATADIR}/metainfo"
	)
	install(IMPORTED_RUNTIME_ARTIFACTS m12
		TYPE BIN
	)
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/circuit/TS9347/TS9347_Texture_Character_Set.bmp"
		DESTINATION "${CMAKE_INSTALL_DATADIR}/M12/ressources"
	)
	install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/circuit/ROM_256k/Bz6.rom"
		DESTINATION "${CMAKE_INSTALL_DATADIR}/M12/rom"
	)
	
	set(CPACK_GENERATOR AppImage DEB)
	
	#AppImage specific
	set(CPACK_PACKAGE_ICON "${CMAKE_PROJECT_NAME}.svg")
	set(CPACK_APPIMAGE_TOOL_EXECUTABLE appimagetool-x86_64.AppImage)
	if (APPIMAGE_INCLUDE_SHARED_LIBS)
		install(CODE [[
			file(GET_RUNTIME_DEPENDENCIES
				EXECUTABLES $<TARGET_FILE:m12>
				RESOLVED_DEPENDENCIES_VAR resolved_deps
			)
			foreach(dep ${resolved_deps})
				file(COPY ${dep} DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)
				file(REAL_PATH ${dep} resolved_dep_path)
				file(COPY ${resolved_dep_path} DESTINATION ${CMAKE_INSTALL_PREFIX}/lib)
			endforeach()
		]])
	endif()
	
	#DEB specific
	set(CPACK_DEBIAN_PACKAGE_NAME "${CMAKE_PROJECT_NAME}${PROJECT_NAME_SUFFIX}")
	set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "${CPU_ARCHITECTURE}")
	set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
	set(CPACK_DEBIAN_PACKAGE_RELEASE 1)
	set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Yves Landemarre")
	set(CPACK_DEBIAN_PACKAGE_DESCRIPTION "Emulateur du Minitel 12 Philips")
	set(CPACK_DEBIAN_PACKAGE_SECTION "games")
	set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/EcrouVis/Minitel")
	set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS On)
endif()

set(CPACK_PACKAGE_FILE_NAME "${CMAKE_PROJECT_NAME}${PROJECT_NAME_SUFFIX}-${CMAKE_PROJECT_VERSION}-${CPU_ARCHITECTURE}")
set(CPACK_PACKAGE_VENDOR "")
SET(CPACK_OUTPUT_FILE_PREFIX ./out)
include(CPack)
