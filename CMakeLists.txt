cmake_minimum_required(VERSION 3.16)

project(DataStructureCourseDesign LANGUAGES CXX)

# 所有目标使用 C++17；代码没有依赖第三方库。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# A-1 命令行程序：组长负责主控和菜单，组员A/B/C提供队列、栈、链表、
# 车辆类型和文件模块。该目标不链接任何 STL 容器实现。
add_executable(A1_ParkingManagement
    src/A1_ParkingManagement/main.cpp
    src/A1_ParkingManagement/ParkingTypes.cpp
    src/A1_ParkingManagement/WaitingLane.cpp
    src/A1_ParkingManagement/UndergroundStack.cpp
    src/A1_ParkingManagement/GroundOrderedList.cpp
    src/A1_ParkingManagement/FeePolicy.cpp
    src/A1_ParkingManagement/ParkingLotSystem.cpp
)

# B-8 命令行程序：组员B提供 ScoreBST，组员A提供输入，组员C提供显示。
add_executable(B8_ScoreChart
    src/B8_ScoreChart/main.cpp
    src/B8_ScoreChart/ScoreBST.cpp
    src/B8_ScoreChart/ScoreInput.cpp
    src/B8_ScoreChart/BarChartRenderer.cpp
)

if(WIN32)
    # 交互式界面由组长集成；A-1 和 B-8 使用同一份核心源码，
    # 因此浏览器操作与命令行操作共享完全相同的业务逻辑。
    add_executable(CourseDesignGUI
        src/GuiServer/main.cpp
        src/A1_ParkingManagement/ParkingTypes.cpp
        src/A1_ParkingManagement/WaitingLane.cpp
        src/A1_ParkingManagement/UndergroundStack.cpp
        src/A1_ParkingManagement/GroundOrderedList.cpp
        src/A1_ParkingManagement/FeePolicy.cpp
        src/A1_ParkingManagement/ParkingLotSystem.cpp
        src/B8_ScoreChart/ScoreBST.cpp
        src/B8_ScoreChart/ScoreInput.cpp
        src/B8_ScoreChart/BarChartRenderer.cpp
    )
    target_include_directories(CourseDesignGUI PRIVATE
        src/A1_ParkingManagement
        src/B8_ScoreChart
    )
    target_link_libraries(CourseDesignGUI PRIVATE ws2_32 shell32)
endif()

enable_testing()

# 测试目标直接链接核心类，不经过 main()，便于定位具体数据结构问题。
add_executable(Test_A1
    tests/test_a1.cpp
    src/A1_ParkingManagement/ParkingTypes.cpp
    src/A1_ParkingManagement/WaitingLane.cpp
    src/A1_ParkingManagement/UndergroundStack.cpp
    src/A1_ParkingManagement/GroundOrderedList.cpp
    src/A1_ParkingManagement/FeePolicy.cpp
    src/A1_ParkingManagement/ParkingLotSystem.cpp
)
target_include_directories(Test_A1 PRIVATE src/A1_ParkingManagement)

add_executable(Test_B8
    tests/test_b8.cpp
    src/B8_ScoreChart/ScoreBST.cpp
    src/B8_ScoreChart/BarChartRenderer.cpp
)
target_include_directories(Test_B8 PRIVATE src/B8_ScoreChart)

add_executable(Test_MemberA
    tests/test_member_a.cpp
    src/A1_ParkingManagement/ParkingTypes.cpp
    src/A1_ParkingManagement/WaitingLane.cpp
    src/B8_ScoreChart/ScoreInput.cpp
)
target_include_directories(Test_MemberA PRIVATE
    src/A1_ParkingManagement
    src/B8_ScoreChart
)

add_executable(Test_MemberB
    tests/test_member_b.cpp
    src/A1_ParkingManagement/ParkingTypes.cpp
    src/A1_ParkingManagement/UndergroundStack.cpp
    src/A1_ParkingManagement/GroundOrderedList.cpp
    src/B8_ScoreChart/ScoreBST.cpp
)
target_include_directories(Test_MemberB PRIVATE
    src/A1_ParkingManagement
    src/B8_ScoreChart
)

add_executable(Test_MemberC
    tests/test_member_c.cpp
    src/A1_ParkingManagement/ParkingTypes.cpp
    src/B8_ScoreChart/ScoreBST.cpp
    src/B8_ScoreChart/BarChartRenderer.cpp
)
target_include_directories(Test_MemberC PRIVATE
    src/A1_ParkingManagement
    src/B8_ScoreChart
)

add_executable(Test_Liu
    tests/test_liu.cpp
    src/A1_ParkingManagement/ParkingTypes.cpp
    src/A1_ParkingManagement/WaitingLane.cpp
    src/A1_ParkingManagement/UndergroundStack.cpp
    src/A1_ParkingManagement/GroundOrderedList.cpp
    src/A1_ParkingManagement/FeePolicy.cpp
    src/A1_ParkingManagement/ParkingLotSystem.cpp
    src/B8_ScoreChart/ScoreBST.cpp
    src/B8_ScoreChart/BarChartRenderer.cpp
)
target_include_directories(Test_Liu PRIVATE
    src/A1_ParkingManagement
    src/B8_ScoreChart
)

# 在 MinGW 下静态链接运行库，避免换电脑验收时因缺少 libstdc++ 等 DLL 无法启动。
if(MINGW)
    foreach(target
            A1_ParkingManagement
            B8_ScoreChart
            Test_A1
            Test_B8
            Test_MemberA
            Test_MemberB
            Test_MemberC
            Test_Liu)
        target_link_options(${target} PRIVATE -static)
    endforeach()
    if(TARGET CourseDesignGUI)
        target_link_options(CourseDesignGUI PRIVATE -static)
    endif()
endif()

add_test(NAME A1_Core_Test COMMAND Test_A1)
add_test(NAME B8_Core_Test COMMAND Test_B8)
add_test(NAME MemberA_Acceptance COMMAND Test_MemberA)
add_test(NAME MemberB_Acceptance COMMAND Test_MemberB)
add_test(NAME MemberC_Acceptance COMMAND Test_MemberC)
add_test(NAME Liu_Integration_Acceptance COMMAND Test_Liu)


