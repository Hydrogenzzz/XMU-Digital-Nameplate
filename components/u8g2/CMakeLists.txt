cmake_minimum_required(VERSION 3.16)

set(U8G2_REPO_DIR ${CMAKE_CURRENT_LIST_DIR}/u8g2)

if(NOT EXISTS ${U8G2_REPO_DIR}/.git)
    message(STATUS "Cloning u8g2 2.36.19 into ${U8G2_REPO_DIR} ...")
    execute_process(
        COMMAND git clone --depth 1 --branch 2.36.19
                https://github.com/olikraus/u8g2.git
                ${U8G2_REPO_DIR}
        RESULT_VARIABLE U8G2_CLONE_RESULT
    )
    if(NOT U8G2_CLONE_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to clone u8g2 repository")
    endif()
endif()

file(GLOB U8G2_SRC_FILES ${U8G2_REPO_DIR}/csrc/*.c)

idf_component_register(
    SRCS ${U8G2_SRC_FILES}
    INCLUDE_DIRS ${U8G2_REPO_DIR}/csrc
)
