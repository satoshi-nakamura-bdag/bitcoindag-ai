cmake_minimum_required(VERSION 3.16)
project(bitcoindag_ai VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Host reference backend only; mobile crypto providers will be selected per platform.
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_library(bdaghash-candidate0 src/bdaghash_candidate0.c)
target_include_directories(bdaghash-candidate0 PUBLIC include)
target_link_libraries(bdaghash-candidate0 PUBLIC OpenSSL::Crypto)
target_compile_options(bdaghash-candidate0 PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdaghash-candidate0-tests tests/bdaghash_candidate0_test.c)
target_link_libraries(bdaghash-candidate0-tests PRIVATE bdaghash-candidate0)
target_compile_options(bdaghash-candidate0-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdaghash-candidate0-bench benchmarks/bdaghash_candidate0_bench.c)
target_link_libraries(bdaghash-candidate0-bench PRIVATE bdaghash-candidate0)
target_compile_options(bdaghash-candidate0-bench PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-node src/main.c)
target_compile_options(bdag-node PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-simulator sim/simulator.c)
target_compile_options(bdag-simulator PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_library(bdag-ledger src/ledger_state.c src/ledger_storage.c src/ledger_file_posix.c)
target_include_directories(bdag-ledger PUBLIC include)
target_compile_options(bdag-ledger PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(ledger-state-tests tests/ledger_state_test.c)
target_link_libraries(ledger-state-tests PRIVATE bdag-ledger)
target_compile_definitions(ledger-state-tests PRIVATE _POSIX_C_SOURCE=200809L)
if(CMAKE_SYSTEM_NAME MATCHES "Linux|Android" AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_link_options(ledger-state-tests PRIVATE
        -Wl,--wrap=write -Wl,--wrap=fsync -Wl,--wrap=rename
    )
endif()
target_compile_options(ledger-state-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_library(bdag-utxo src/bdag_utxo.c)
target_include_directories(bdag-utxo PUBLIC include)
target_compile_options(bdag-utxo PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-utxo-tests tests/bdag_utxo_test.c)
target_link_libraries(bdag-utxo-tests PRIVATE bdag-utxo)
target_compile_options(bdag-utxo-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_library(bdag-dao-treasury src/dao_treasury.c)
target_include_directories(bdag-dao-treasury PUBLIC include)
target_compile_options(bdag-dao-treasury PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(dao-treasury-tests tests/dao_treasury_test.c)
target_link_libraries(dao-treasury-tests PRIVATE bdag-dao-treasury)
target_compile_options(dao-treasury-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

enable_testing()
add_test(NAME bdaghash_candidate0_test COMMAND bdaghash-candidate0-tests)
add_test(NAME node_smoke_test COMMAND bdag-node --version)
add_test(NAME consensus_simulator_test COMMAND bdag-simulator)
add_test(NAME ledger_state_test COMMAND ledger-state-tests)
add_test(NAME dao_treasury_test COMMAND dao-treasury-tests)
add_test(NAME bdag_utxo_test COMMAND bdag-utxo-tests)
add_executable(bdaghash-candidate0-lite benchmarks/bdaghash_candidate0_lite.c)
target_link_libraries(bdaghash-candidate0-lite PRIVATE bdaghash-candidate0)
target_compile_definitions(bdaghash-candidate0-lite PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(bdaghash-candidate0-lite PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)
add_executable(bdaghash-candidate0-batch-compare benchmarks/bdaghash_candidate0_batch_compare.c)
target_link_libraries(bdaghash-candidate0-batch-compare PRIVATE bdaghash-candidate0)
target_compile_definitions(bdaghash-candidate0-batch-compare PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(bdaghash-candidate0-batch-compare PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)
add_executable(bdaghash-candidate0-resume
    benchmarks/bdaghash_candidate0_resume.c
)
target_link_libraries(bdaghash-candidate0-resume PRIVATE bdaghash-candidate0)
target_compile_options(bdaghash-candidate0-resume PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdaghash-candidate0-disk-resume
    benchmarks/bdaghash_candidate0_disk_resume.c
)
target_link_libraries(bdaghash-candidate0-disk-resume PRIVATE bdaghash-candidate0)
target_compile_options(bdaghash-candidate0-disk-resume PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_library(bdag-crypto src/bdag_crypto_openssl.c)
target_include_directories(bdag-crypto PUBLIC include)
target_link_libraries(bdag-crypto PUBLIC OpenSSL::Crypto)
target_compile_options(bdag-crypto PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_library(bdag-utxo-storage
    src/bdag_utxo_storage.c
    src/bdag_utxo_file_posix.c
)
target_include_directories(bdag-utxo-storage PUBLIC include)
target_link_libraries(bdag-utxo-storage PUBLIC bdag-utxo bdag-crypto)
target_compile_options(bdag-utxo-storage PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-utxo-storage-tests tests/bdag_utxo_storage_test.c)
target_link_libraries(bdag-utxo-storage-tests PRIVATE bdag-utxo-storage)
target_compile_definitions(bdag-utxo-storage-tests PRIVATE _POSIX_C_SOURCE=200809L)
target_compile_options(bdag-utxo-storage-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-crypto-tests tests/bdag_crypto_test.c)
target_link_libraries(bdag-crypto-tests PRIVATE bdag-crypto)
target_compile_options(bdag-crypto-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)
add_test(NAME bdag_crypto_test COMMAND bdag-crypto-tests)
add_test(NAME bdag_utxo_storage_test COMMAND bdag-utxo-storage-tests)

add_library(bdag-transaction src/bdag_transaction.c)
target_include_directories(bdag-transaction PUBLIC include)
target_link_libraries(bdag-transaction PUBLIC bdag-crypto bdag-utxo)
target_compile_options(bdag-transaction PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-transaction-tests tests/bdag_transaction_test.c)
target_link_libraries(bdag-transaction-tests PRIVATE bdag-transaction)
target_compile_options(bdag-transaction-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)
add_test(NAME bdag_transaction_test COMMAND bdag-transaction-tests)

add_library(bdag-emission src/bdag_emission.c)
target_include_directories(bdag-emission PUBLIC include)
target_compile_options(bdag-emission PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-emission-tests tests/bdag_emission_test.c)
target_link_libraries(bdag-emission-tests PRIVATE bdag-emission)
target_compile_options(bdag-emission-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_test(NAME bdag_emission_test COMMAND bdag-emission-tests)

add_library(bdag-block src/bdag_block.c)
target_include_directories(bdag-block PUBLIC include)
target_link_libraries(bdag-block PUBLIC bdag-transaction bdag-crypto)
target_compile_options(bdag-block PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-block-tests tests/bdag_block_test.c)
target_link_libraries(bdag-block-tests PRIVATE bdag-block)
target_compile_options(bdag-block-tests PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)
add_test(NAME bdag_block_test COMMAND bdag-block-tests)
