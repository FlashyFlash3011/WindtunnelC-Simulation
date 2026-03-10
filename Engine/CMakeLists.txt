cmake_minimum_required(VERSION 3.20)

file(GLOB_RECURSE ENGINE_SOURCES "src/*.cpp")
file(GLOB_RECURSE ENGINE_HEADERS "include/*.h")

add_library(WindtunnelEngine SHARED
    ${ENGINE_SOURCES}
    ${ENGINE_HEADERS}
)

target_compile_definitions(WindtunnelEngine PRIVATE ENGINE_EXPORTS)

target_include_directories(WindtunnelEngine
    PUBLIC  "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(WindtunnelEngine
    PRIVATE
        GLEW::GLEW
        glm::glm
        tinyobjloader::tinyobjloader
        OpenGL::GL
        opengl32
        gdi32
        user32
)

target_compile_features(WindtunnelEngine PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(WindtunnelEngine PRIVATE /W3 /MP /EHsc /permissive-)
    # Suppress "decorated name length exceeded" warning from STL + MSVC
    target_compile_options(WindtunnelEngine PRIVATE /wd4503)
endif()
