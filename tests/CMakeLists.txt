# DSP test: plain C++, no JUCE.
add_executable(HansokuDspTest dsp_test.cpp)
target_include_directories(HansokuDspTest PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_features(HansokuDspTest PRIVATE cxx_std_20)
add_test(NAME dsp COMMAND HansokuDspTest)

# UI snapshot: renders the editor offscreen to a PNG (usage: HansokuSnapshot out.png [scale]).
juce_add_console_app(HansokuSnapshot PRODUCT_NAME "HansokuSnapshot")
target_sources(HansokuSnapshot PRIVATE snapshot.cpp)
target_link_libraries(HansokuSnapshot PRIVATE HansokuCore juce::juce_recommended_warning_flags)

# Offline render: HansokuRender in.wav out.wav [mode] [loop] [band] [fade]
juce_add_console_app(HansokuRender PRODUCT_NAME "HansokuRender")
target_sources(HansokuRender PRIVATE render.cpp)
target_link_libraries(HansokuRender PRIVATE HansokuCore juce::juce_recommended_warning_flags)
