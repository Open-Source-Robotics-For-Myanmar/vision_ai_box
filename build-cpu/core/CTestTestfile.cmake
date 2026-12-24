# CMake generated Testfile for 
# Source directory: /home/mr_robot/Desktop/Git/vision_ai_box/core
# Build directory: /home/mr_robot/Desktop/Git/vision_ai_box/build-cpu/core
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(plugin_latency_tests "/home/mr_robot/Desktop/Git/vision_ai_box/build-cpu/bin/plugin_latency_tests" "/home/mr_robot/Desktop/Git/vision_ai_box/build-cpu/test-plugins")
set_tests_properties(plugin_latency_tests PROPERTIES  TIMEOUT "10" _BACKTRACE_TRIPLES "/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;141;add_test;/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;0;")
add_test(seek_view_tests "/home/mr_robot/Desktop/Git/vision_ai_box/build-cpu/bin/seek_view_tests")
set_tests_properties(seek_view_tests PROPERTIES  _BACKTRACE_TRIPLES "/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;146;add_test;/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;0;")
add_test(recording_clock_tests "/home/mr_robot/Desktop/Git/vision_ai_box/build-cpu/bin/recording_clock_tests")
set_tests_properties(recording_clock_tests PROPERTIES  _BACKTRACE_TRIPLES "/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;149;add_test;/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;0;")
add_test(pipeline_tests "/home/mr_robot/Desktop/Git/vision_ai_box/build-cpu/bin/pipeline_tests")
set_tests_properties(pipeline_tests PROPERTIES  TIMEOUT "15" _BACKTRACE_TRIPLES "/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;153;add_test;/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;0;")
add_test(stream_clock_tests "/home/mr_robot/Desktop/Git/vision_ai_box/build-cpu/bin/stream_clock_tests")
set_tests_properties(stream_clock_tests PROPERTIES  _BACKTRACE_TRIPLES "/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;157;add_test;/home/mr_robot/Desktop/Git/vision_ai_box/core/CMakeLists.txt;0;")
