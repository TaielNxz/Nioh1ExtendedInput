include(FetchContent)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(minhook
    URL "https://codeload.github.com/TsudaKageyu/minhook/tar.gz/refs/tags/v1.3.4"
    URL_HASH SHA256=1AEBEAE4CA898330C507860ACC2FCA2EB335FE446A3A2B8444C3BF8B2660A14E
    TLS_VERIFY ON
)
FetchContent_MakeAvailable(minhook)
