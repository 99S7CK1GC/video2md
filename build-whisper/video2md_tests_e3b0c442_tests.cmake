add_test([=[CliTests.ParsesValidArgumentsAndDefaults]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=CliTests.ParsesValidArgumentsAndDefaults]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[CliTests.ParsesValidArgumentsAndDefaults]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:32]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[CliTests.ParsesVersionFlagWithoutInput]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=CliTests.ParsesVersionFlagWithoutInput]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[CliTests.ParsesVersionFlagWithoutInput]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:55]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[CliTests.ThrowsOnMissingFlagValue]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=CliTests.ThrowsOnMissingFlagValue]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[CliTests.ThrowsOnMissingFlagValue]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:64]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[CliTests.DetectsUrlsVsLocalPaths]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=CliTests.DetectsUrlsVsLocalPaths]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[CliTests.DetectsUrlsVsLocalPaths]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:73]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkdownTests.SlugifiesAndEscapesFrontmatter]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=MarkdownTests.SlugifiesAndEscapesFrontmatter]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkdownTests.SlugifiesAndEscapesFrontmatter]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:80]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MarkdownTests.RendersObsidianNoteStructure]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=MarkdownTests.RendersObsidianNoteStructure]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MarkdownTests.RendersObsidianNoteStructure]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:89]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[MediaTests.LoadsMono16kWavIntoNormalizedFloats]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=MediaTests.LoadsMono16kWavIntoNormalizedFloats]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[MediaTests.LoadsMono16kWavIntoNormalizedFloats]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:109]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[SummarizerTests.EscapesJsonAndExtractsGeminiText]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=SummarizerTests.EscapesJsonAndExtractsGeminiText]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[SummarizerTests.EscapesJsonAndExtractsGeminiText]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:143]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
add_test([=[ProcessTests.ExecutesSubprocessWithoutShell]=]  /home/ayoub/Projects/video2md/build-whisper/video2md_tests [==[--gtest_filter=ProcessTests.ExecutesSubprocessWithoutShell]==] --gtest_also_run_disabled_tests)
set_tests_properties([=[ProcessTests.ExecutesSubprocessWithoutShell]=]
  PROPERTIES
    
    _CMAKE_TEST_BUILD_DEPENDS [==[/home/ayoub/Projects/video2md/build-whisper/video2md_tests]==]
    DEF_SOURCE_LINE [==[/home/ayoub/Projects/video2md/tests/video2md_test.cpp:150]==]
    WORKING_DIRECTORY [==[/home/ayoub/Projects/video2md/build-whisper]==]
    SKIP_REGULAR_EXPRESSION [==[\[  SKIPPED \]]==]
    
)
set(video2md_tests_TESTS [==[CliTests.ParsesValidArgumentsAndDefaults]==] [==[CliTests.ParsesVersionFlagWithoutInput]==] [==[CliTests.ThrowsOnMissingFlagValue]==] [==[CliTests.DetectsUrlsVsLocalPaths]==] [==[MarkdownTests.SlugifiesAndEscapesFrontmatter]==] [==[MarkdownTests.RendersObsidianNoteStructure]==] [==[MediaTests.LoadsMono16kWavIntoNormalizedFloats]==] [==[SummarizerTests.EscapesJsonAndExtractsGeminiText]==] [==[ProcessTests.ExecutesSubprocessWithoutShell]==])
