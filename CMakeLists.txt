cmake_minimum_required(VERSION 3.28)
project(Tapr)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(exec Tapr)
set(src
	src/main.c
	src/plug/plug_helpers.c
)

add_executable(${exec} ${src})

set(preview_dir "${CMAKE_CURRENT_SOURCE_DIR}/resources/sync_bm")
set(preview_chart "${preview_dir}/ - _sync music (extended) (Furry) [calibrate].osu")
set(preview_audio "${preview_dir}/audio.mp3")
set(preview_source "${CMAKE_CURRENT_BINARY_DIR}/preview_assets.c")
add_custom_command(
	OUTPUT "${preview_source}"
	COMMAND "${CMAKE_COMMAND}"
		"-DCHART=${preview_chart}" "-DAUDIO=${preview_audio}" "-DOUTPUT=${preview_source}"
		-P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_preview.cmake"
	DEPENDS "${preview_chart}" "${preview_audio}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_preview.cmake"
	VERBATIM
)
add_library(tapr_preview STATIC "${preview_source}")
set_target_properties(tapr_preview PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(RELEASE "Link the game code into Tapr instead of hot reloading it" OFF)
set(game_sources
	src/plug/plug.c
	src/game/game.c
	src/game/config.c
	src/objects/objects.c
	src/objects/beatmap.c
	src/game/game_play.c
	src/game/menu.c
	src/game/settings.c
	src/game/song_select.c
	src/utilities.c

	vendor/miniz/miniz.c # vendored
)

target_include_directories(${exec} PRIVATE
	${CMAKE_SOURCE_DIR}/include
	${CMAKE_SOURCE_DIR}/vendor/miniz
)

target_compile_options(${exec} PRIVATE
	-fpermissive
)

if(UNIX)
	target_include_directories(${exec} SYSTEM PUBLIC
		${CMAKE_SOURCE_DIR}/vendor/raylib/unix/include
	)
	target_link_directories(${exec} PUBLIC
		${CMAKE_SOURCE_DIR}/vendor/raylib/unix/lib
	)
	if(RELEASE)
		target_sources(${exec} PRIVATE ${game_sources})
		target_link_libraries(${exec} PRIVATE tapr_preview)
		target_compile_definitions(${exec} PRIVATE RELEASE)
		target_compile_options(${exec} PRIVATE
			-fpermissive
			-O3
		)
	else()
		# The loader opens ./build/libplug.so from the project root.
		add_library(plug SHARED ${game_sources})
		set_target_properties(plug PROPERTIES
			SUFFIX ".so"
			LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}>"
		)
		target_include_directories(plug PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${CMAKE_CURRENT_SOURCE_DIR}/vendor/miniz
		)
		target_include_directories(plug SYSTEM PRIVATE ${CMAKE_SOURCE_DIR}/vendor/raylib/unix/include)
		target_link_directories(plug PRIVATE ${CMAKE_SOURCE_DIR}/vendor/raylib/unix/lib)
		target_link_libraries(plug PRIVATE raylib tapr_preview m)
		target_link_libraries(${exec} PRIVATE ${CMAKE_DL_LIBS})
		add_dependencies(${exec} plug)
	endif()
	target_link_libraries(${exec} PUBLIC
		raylib
		m
	)
elseif(WIN32)
	target_sources(${exec} PRIVATE ${game_sources})
	target_compile_definitions(${exec} PRIVATE RELEASE)
	target_include_directories(${exec} SYSTEM PUBLIC
		${CMAKE_SOURCE_DIR}/vendor/raylib/windows/include
	)
	target_link_directories(${exec} PUBLIC
		${CMAKE_SOURCE_DIR}/vendor/raylib/windows/lib
	)
	if(RELEASE)
		target_link_options(${exec} PRIVATE "-mwindows")
		target_compile_options(${exec} PRIVATE
			-fpermissive
			-O3
		)
	endif()
	target_link_libraries(${exec} PRIVATE
		tapr_preview
		raylib
		gdi32
		winmm
	)
endif()
