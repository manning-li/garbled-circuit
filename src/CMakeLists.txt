add_executable(garbled_circuits
    main.cpp

    circuit/dot_generator.cpp
    circuit/evaluator.cpp
    circuit/parser.cpp

    crypto/crypto_utils.cpp

    garbling/grr3_pnp/evaluator.cpp
    garbling/grr3_pnp/garbler.cpp
    garbling/pnp/evaluator.cpp
    garbling/pnp/garbler.cpp
    garbling/yao/evaluator.cpp
    garbling/yao/garbler.cpp
    garbling/evaluator_base.cpp
    garbling/garbler_base.cpp

    utils/file_utils.cpp
    utils/rpc_utils.cpp

    test/rpc_client.cpp
    test/rpc_server.cpp
    test/tester.cpp
)

target_include_directories(garbled_circuits PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_options(garbled_circuits PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_compile_definitions(garbled_circuits PRIVATE
    PROJECT_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)

target_link_libraries(garbled_circuits PRIVATE
    OpenSSL::Crypto
)