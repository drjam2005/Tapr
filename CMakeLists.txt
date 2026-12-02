cmake_minimum_required(VERSION 3.28)
project(Tapr)

set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(exec Tapr)
set(src
	src/main.c
	src/objects/objects.c
	src/objects/beatmap.c
	src/objects/game_state.c
)

add_executable(${exec} ${src})

target_include_directories(${exec} PRIVATE
	${CMAKE_SOURCE_DIR}/include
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
		target_compile_options(${exec} PRIVATE
			-fpermissive
			-O3
		)
	endif()
	target_link_libraries(${exec} PUBLIC
		raylib
	)
elseif(WIN32)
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
		raylib
		gdi32
		winmm
	)
endif()
