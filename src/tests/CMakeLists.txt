set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests/)



set(BASIC_TESTS
    compile_test.cpp
    decimal_test.cpp
    pubsub.cpp
    strategy_publisher.cpp
    mem_storage_test.cpp
    storage_replication_msgbus.cpp
    tardis_source_test.cpp
    algoseek_source_test.cpp
    config_datasource_test.cpp
    merged_source_test.cpp
    serializer.cpp
    signals.cpp
    ta.cpp
    websocket_binance.cpp
    logger.cpp
    hub.cpp
    timer.cpp
    csv_report.cpp
    json_report.cpp
    config.cpp
    strategy_fragment.cpp
    replay_csv.cpp
    trade_qualifier.cpp
    trth_source_test.cpp
    auction_phase_tracker_test.cpp
    persistent.cpp
    json_number.cpp
    sim_instrument_identity.cpp
    sim_last_quote_per_instrument.cpp
    sim_auction_test.cpp
    order_status_consistency.cpp
    cli.cpp
    queue_as_stream.cpp
    history_formats.cpp
    csv_history_source.cpp
    var_inspector_test.cpp
    storage_dump_test.cpp
    thread_executor.cpp
    simple_ini.cpp
    position_test.cpp
)



foreach (testFile ${BASIC_TESTS})
    string(REGEX MATCH "([^\/]+$)" filename ${testFile})
    string(REGEX MATCH "[^.]*" executable_name test_${filename})
    add_executable(${executable_name} ${testFile})
    target_link_libraries(${executable_name} PRIVATE quarkbot::sdk quarkbot::backtest)
    target_compile_definitions(${executable_name} PRIVATE
        MODULE_PATH="${CMAKE_LIBRARY_OUTPUT_DIRECTORY}"
        TEST_DATA_PATH="${CMAKE_CURRENT_LIST_DIR}/data"
    )
    add_test(NAME "tests/${filename}" COMMAND ${executable_name})
endforeach()

# --- order matching math ---
# Prints EXPECTED vs ACTUAL for every order type. Scenarios tagged KNOWN OPEN are
# reported but do not fail; anything else that differs fails the test.
add_executable(test_sim_order_type_math sim_order_type_math.cpp)
target_link_libraries(test_sim_order_type_math PRIVATE quarkbot::sdk quarkbot::backtest)
add_test(NAME "tests/sim_order_type_math" COMMAND test_sim_order_type_math)

# --- replace continues the replaced order (quantity is the chain's total) ---
add_executable(test_sim_replace sim_replace_test.cpp)
target_link_libraries(test_sim_replace PRIVATE quarkbot::sdk quarkbot::backtest)
add_test(NAME "tests/sim_replace_test" COMMAND test_sim_replace)

# --- fixture plugin + test for the shared object module loader (somodule.hpp) ---

add_library(test_somodule_plugin SHARED plugins/test_plugin.cpp plugins/plugin_common.hpp)
target_link_libraries(test_somodule_plugin PRIVATE quarkbot::sdk)

add_executable(test_somodule_test somodule_test.cpp)
target_link_libraries(test_somodule_test PRIVATE quarkbot::sdk quarkbot::impl)
target_compile_definitions(test_somodule_test PRIVATE
    TEST_PLUGIN_PATH="$<TARGET_FILE:test_somodule_plugin>"
)
add_dependencies(test_somodule_test test_somodule_plugin)
add_test(NAME "tests/somodule_test" COMMAND test_somodule_test)

# --- LevelDB storage test ---
# QUARKBOT_LEVELDB stays OFF even under QUARKBOT_TESTS (it needs libleveldb-dev),
# so this test is registered only when the component is actually built.
if (QUARKBOT_LEVELDB)
    add_executable(test_leveldb_storage_test leveldb_storage_test.cpp)
    target_link_libraries(test_leveldb_storage_test PRIVATE quarkbot::sdk quarkbot::impl ${LEVELDB_LIBRARIES})
    add_test(NAME "tests/leveldb_storage_test" COMMAND test_leveldb_storage_test)

    add_executable(test_backtest_storage_config backtest_storage_config.cpp)
    target_link_libraries(test_backtest_storage_config PRIVATE quarkbot::sdk quarkbot::backtest ${LEVELDB_LIBRARIES})
    add_test(NAME "tests/backtest_storage_config" COMMAND test_backtest_storage_config)
endif()

