#ifndef TEST_RPC_SERVER_H
#define TEST_RPC_SERVER_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace test {

template <typename GarblerType>
class RpcServer {
 public:
  explicit RpcServer(GarblerType& garbler) : garbler_(garbler) {}

  void Start(int port);

 private:
  void SendGarbledCircuit();
  void SendInputLabels();
  void SendOutput();

  void CloseSockets();

  GarblerType& garbler_;

  int server_socket_ = -1;
  int client_socket_ = -1;
};

}  // namespace test

#endif  // TEST_RPC_SERVER_H