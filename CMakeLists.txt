# 易慧家蓝牙 MESH 网关 —— ESP-IDF 工程入口
# 分层：bsp（板级/平台）/ driver（外设与链路）/ proto（协议编解码，纯 C）/ service（业务状态机）/ app（装配）
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(evecca_gateway)
