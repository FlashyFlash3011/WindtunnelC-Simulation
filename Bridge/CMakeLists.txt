cmake_minimum_required(VERSION 3.20)

if(NOT MSVC)
    message(STATUS "Bridge requires MSVC /clr — skipping on this compiler.")
    return()
endif()

add_library(WindtunnelBridge SHARED
    src/EngineWrapper.cpp
)

# Enable C++/CLI mixed-mode
set_target_properties(WindtunnelBridge PROPERTIES
    COMMON_LANGUAGE_RUNTIME ""
    VS_DOTNET_TARGET_FRAMEWORK_VERSION "v4.8"
)

target_include_directories(WindtunnelBridge PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/Engine/include"
)

target_link_libraries(WindtunnelBridge PRIVATE WindtunnelEngine)

# /clr is incompatible with /EHsc; remove it then add /EHa
foreach(flag_var CMAKE_CXX_FLAGS CMAKE_CXX_FLAGS_DEBUG CMAKE_CXX_FLAGS_RELEASE)
    string(REPLACE "/EHsc" "" ${flag_var} "${${flag_var}}")
    string(REPLACE "/RTC1" "" ${flag_var} "${${flag_var}}")
endforeach()

target_compile_options(WindtunnelBridge PRIVATE /clr /EHa /W3 /wd4949 /wd4996)

set_target_properties(WindtunnelBridge PROPERTIES
    VS_DOTNET_REFERENCES "System;System.Core"
)
