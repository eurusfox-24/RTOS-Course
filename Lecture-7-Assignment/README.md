# Lecture 7 Assignment - Sharing a Buffer with Semaphores

Five producers each write their ID three times. Two consumers share the 15 reads. The [sketch](Assignment_Starter/Assignment_Starter.ino) uses a five-slot circular buffer.

## Prediction before testing

When the buffer fills, `xSemaphoreTake(emptySlots, portMAX_DELAY)` will block further writes. A producer can continue after a consumer reads a value and gives back one slot.

## How it works

1. **What does `emptySlots` count?** It counts slots a producer can reserve. It starts at five because the buffer starts empty. A producer takes a slot before writing and gives `filledSlots` when done.
2. **What does `filledSlots` count?** It counts values a consumer can claim. It starts at zero. A consumer waits here if there is nothing to read, then gives `emptySlots` after reading.
3. **What does the mutex protect?** It protects the array, the read and write positions, and the read counters. Both tasks reserve a slot or a value before taking the mutex. They release it before signaling the other side. The delays are outside the mutex.
4. **What changed in the second test?** I changed `CONSUMER_DELAY_MS` from 400 to 1,000. The longest logged producer wait rose from 1,099 ms to 2,899 ms. Both runs still read 15 values. Every ID from 0 to 4 appeared three times, with zero invalid values.

## Serial Monitor

Both runs used an ESP32-S3-DevKitC-1 v1.1 at 115200 baud. Open the [Serial Monitor log](serial-monitor.txt) to see both runs. The sketch is set to 400 ms.

AI helped complete the synchronization code and draft the notes. The code was checked on the ESP32-S3 at both delays by counting the consumer reads in Serial Monitor.
