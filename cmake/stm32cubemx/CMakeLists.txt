
set(MX_Include_Dirs
${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Inc
${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/CMSIS/Device/ST/STM32F4xx/Include
${CMAKE_CURRENT_SOURCE_DIR}/../../Drivers/CMSIS/Include
)

set(MX_Application_Src
${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/main.c
${CMAKE_CURRENT_SOURCE_DIR}/../../Core/Src/system_stm32f4xx.c
${CMAKE_CURRENT_SOURCE_DIR}/../../startup_stm32f401xe.s
)

add_library(stm32cubemx INTERFACE)

target_include_directories(stm32cubemx INTERFACE
${MX_Include_Dirs}
)

target_compile_definitions(stm32cubemx INTERFACE
STM32F401xE
)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
${MX_Application_Src}
)
