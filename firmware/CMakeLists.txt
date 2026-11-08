cmake_minimum_required(VERSION 3.16.0)
# Firmware version (semantic, compared on OTA, Task 22). Bump with every release.
set(PROJECT_VER "0.22.0")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(cannabis_autopot)
