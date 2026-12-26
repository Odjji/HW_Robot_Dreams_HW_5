qt_standard_project_setup()

qt_add_executable(qt_test_app
    main.cpp
    core_test_adapter.cpp
    core_test_adapter.h
)

qt_add_qml_module(qt_test_app
    URI TestAppModule
    VERSION 1.0
    QML_FILES
        main.qml
)

target_link_libraries(qt_test_app PRIVATE core Qt6::Quick Qt6::QuickControls2)

