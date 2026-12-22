# Hardware validation — 22 December 2026

Observed in STM32CubeIDE on the NUCLEO-F446RE master and STM32F407G-DISC1 slave. The user performed functional and endurance tests on both boards.

| Check | Observed result |
|---|---|
| Master receives A1 B2 C3 D4 | Correct |
| Slave receives 11 22 33 44 | Correct |
| Master endurance snapshot | 1,015 successful transactions, 0 failures |
| Slave endurance snapshot | 1,163 successful transactions, 0 failures |
| NULL TX / NULL RX / zero length / length 65,536 | SPI_STATUS_BAD_ARGUMENT |
| RX DMA stream already enabled | SPI_STATUS_BUSY |
| Timeout via suppressed TX DMA requests | SPI_STATUS_TIMEOUT |
| Software-injected DMA error | SPI_STATUS_DMA_ERROR |
| Normal transfer after negative tests | SPI_STATUS_OK, pass count 1, fail count 0 |

Counts were observed at different debugger snapshots, not a synchronized transaction accounting experiment. Negative tests are implemented in lab 06's main.c. The timeout and DMA error experiments are software fault injection; they do not establish actual hardware DMA error-flag generation or recovery from an interrupted transaction.

Current limitations: both DMA implementations poll for completion; master timeout is a polling-iteration count rather than a calibrated time; stream-disable waits and slave wait for clocks are not fully bounded. The test-only flags remain in the master lab. Exact transaction resynchronization, concurrent access, and other modes/speeds require further verification. No production or safety certification is claimed.
