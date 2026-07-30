add_executable(what3words-quickstart quickstart.cpp)
target_link_libraries(what3words-quickstart PRIVATE what3words::api)

add_executable(what3words-autosuggest autosuggest.cpp)
target_link_libraries(what3words-autosuggest PRIVATE what3words::api)
