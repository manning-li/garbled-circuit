# RPC Simulation

Currently we use a simple simulation, where server and client run in the same process.

We assume that the garbler is reliable when decoding output lables.

TODO: to implement a real RPC simulation,

1. Design message serialization format and protocols.
2. Use socket to communicate.

### Data Flow

For each test run, one input circuit is evaluated with ten different input samples.

```text
GarblerRpcServer  <---------------------->  GarblerRpcClient
    (Garbler)                                  (Evaluator)
        |                                          |
    Initialize                                 Initialize
        |                                          |
   GarbleCircuit                                   |
        |                                          |
        |<--------- RequestGarbledCircuit ---------|
        |----------- garbled_circuit.bin --------->|
        |                                          |
        |        For each input sample (10x)       |
        |                                          |
        |<---------- RequestInputLabels -----------|
        |------------ input_labels.bin ----------->|
        |                                          |
                                               Evaluate
        |                                          |
        |<----------- SendOutputLabels ------------|
        |                                          |
DecodeOutputLabels                                 |
        |                                          |
      Output                                       |

```