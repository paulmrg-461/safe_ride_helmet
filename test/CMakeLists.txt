cmake_minimum_required(VERSION 3.16)

# ESP-IDF Unity test component.
# Covers: AlertStateMachine, PotholeDetector, PersonDetector.
# Build with:  idf.py -T test build flash monitor
# from the project root.

idf_component_register(
    SRCS
        "test_alert_state_machine.cpp"
        "test_pothole_detector.cpp"
        "test_person_detector.cpp"
        # Production sources under test — no main.cpp.
        "${CMAKE_CURRENT_LIST_DIR}/../main/presentation/AlertStateMachine.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../main/infrastructure/GPIODriver.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../main/infrastructure/TFLiteRunner.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../main/application/PotholeDetector.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../main/application/PersonDetector.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/../main/models/pothole_model.cc"
        "${CMAKE_CURRENT_LIST_DIR}/../main/models/person_model.cc"
    INCLUDE_DIRS
        "."
        "${CMAKE_CURRENT_LIST_DIR}/../main"
        "${CMAKE_CURRENT_LIST_DIR}/../main/domain"
        "${CMAKE_CURRENT_LIST_DIR}/../main/application"
        "${CMAKE_CURRENT_LIST_DIR}/../main/infrastructure"
        "${CMAKE_CURRENT_LIST_DIR}/../main/presentation"
        "${CMAKE_CURRENT_LIST_DIR}/../main/models"
    REQUIRES
        unity
        driver
        esp_timer
        freertos
        esp_psram
        tflite-micro
)
