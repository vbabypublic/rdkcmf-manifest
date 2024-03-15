# Add the executable for rialtotestapp
add_executable(rialtotestapp rialtotestapp.cpp)

# Set C++ standard to 11
set_target_properties(rialtotestapp
    PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED YES
)

# Link GStreamer libraries
target_link_libraries(rialtotestapp
    PRIVATE
    ${GSTREAMERBASE_LIBRARIES}
    ${GSTREAMER_LIBRARIES}
)

# Include GStreamer headers
target_include_directories(rialtotestapp
    PRIVATE
    ${GSTREAMER_INCLUDE_DIRS}
)

