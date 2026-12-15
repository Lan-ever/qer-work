cmake_minimum_required(VERSION 3.21)

project(StudentScoreSystemQt VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Charts)
qt_standard_project_setup()

set(PROJECT_SOURCES
    src/main.cpp
    src/common/StringUtil.cpp
    src/common/Exceptions.cpp
    src/common/Crypto.cpp
    src/model/User.cpp
    src/model/Score.cpp
    src/repository/DataStore.cpp
    src/service/AuthService.cpp
    src/service/GradeService.cpp
    src/service/StatisticsService.cpp
    src/service/LogService.cpp
    src/service/ImportExportService.cpp
    src/service/BackupService.cpp
    src/ui/MainWindow.cpp
    src/ui/StudentPage.cpp
    src/ui/TeacherPage.cpp
    src/ui/AdminPage.cpp
    src/ui/ChartDialog.cpp
    src/ui/MainWindow.h
    src/ui/StudentPage.h
    src/ui/TeacherPage.h
    src/ui/AdminPage.h
    src/ui/ChartDialog.h
    src/ui/QtUtil.h
)

qt_add_executable(StudentScoreSystem WIN32 ${PROJECT_SOURCES})

target_include_directories(StudentScoreSystem PRIVATE src)

target_link_libraries(StudentScoreSystem PRIVATE
    Qt6::Widgets
    Qt6::Charts
    bcrypt
)

set_target_properties(StudentScoreSystem PROPERTIES
    WIN32_EXECUTABLE TRUE
)
