file(GLOB_RECURSE KIT_PLUGIN_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

falcon_add_plugin(KitPlugin ${KIT_PLUGIN_SOURCES})
target_include_directories(KitPlugin PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
# the text of each command branch is checked while compiling
target_compile_features(KitPlugin PRIVATE cxx_std_20)
