set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Quick QuickControls2 Network REQUIRED)

qt_add_executable(operator_app
    main.cpp
    ScenarioListModel.h
    ScenarioListModel.cpp
    NetworkClient.h
    NetworkClient.cpp
    ScenarioData.h
    ScenarioParser.h
)

qt_add_resources(operator_app "app_resources"
    PREFIX "/"
    FILES
        main.qml
)

target_include_directories(operator_app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(operator_app PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
)
