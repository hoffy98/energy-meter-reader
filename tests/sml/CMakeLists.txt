cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(sml_tests LANGUAGES CXX)

# SML source tree lives in the app; reference it relative to this test dir.
set(SML_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../app/src/Metering/SML)

target_include_directories(app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/src
)

target_sources(app PRIVATE
    src/main.cpp
    # ${SML_DIR}/Codec.cpp
    # ${SML_DIR}/Transport.cpp
    # ${SML_DIR}/Message.cpp
    # ${SML_DIR}/Parser.cpp
    # ${SML_DIR}/Serializer.cpp
    # ${SML_DIR}/Types/Status.cpp
    # ${SML_DIR}/Types/Time.cpp
    # ${SML_DIR}/Types/ListEntry.cpp
    # ${SML_DIR}/Types/Value.cpp
    # ${SML_DIR}/Messages/PublicOpenReq.cpp
    # ${SML_DIR}/Messages/PublicOpenRes.cpp
    # ${SML_DIR}/Messages/PublicClose.cpp
    # ${SML_DIR}/Messages/GetListReq.cpp
    # ${SML_DIR}/Messages/GetListRes.cpp
)
