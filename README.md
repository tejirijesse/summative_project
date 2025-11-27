# System Programming Project

This project contains solutions to 5 system programming tasks covering reverse engineering, assembly, C extensions, multithreading, and socket programming.

---

## Structure

```
summative_project/
├── elf_binary_analysis/
│   ├── binary_target.c      # Source code for analysis
│   ├── binary_target        # Compiled binary
│   └── REPORT.md            # Complete analysis report
├── assembly_sensor_log/
│   ├── sensor_log.txt       # Input file
│   └── sensor_reader.s      # Assembly program
├── c_extension_temperature/
│   ├── temperature.c        # C extension
│   ├── setup.py             # Build script
│   └── test.py              # Test script
├── producer_consumer/
│   └── barista_waiter.c     # Multithreaded simulation
├── exam_system/
│   ├── server.c             # Exam server
│   ├── client.c             # Exam client
│   └── questions.txt        # Question bank
└── README.md
```

---

## Q1: ELF Binary Analysis

**Build:**
```bash
cd elf_binary_analysis
gcc -o binary_target binary_target.c -g
```

**Run:**
```bash
./binary_target
```

**Analysis using:**
- `objdump -d binary_target` - Disassembly
- `nm binary_target | grep ' T '` - Functions
- `strace ./binary_target` - System calls (Linux) or `dtruss` (macOS)
- `gdb ./binary_target` - Debugging

**Report:** See `REPORT.md` for complete analysis

---

## Q2: Assembly Program

**Build:**
```bash
cd assembly_sensor_log
clang -o sensor_reader sensor_reader.s
```

**Run:**
```bash
./sensor_reader
```

**Output:** `Total sensor readings: 12`

---

## Q3: C Extension

**Build:**
```bash
cd c_extension_temperature
python3 setup.py build_ext --inplace
```

**Run:**
```bash
python3 test.py
```

**Functions:** min_temp, max_temp, avg_temp, variance_temp, count_readings

---

## Q4: Producer-Consumer

**Build:**
```bash
cd producer_consumer
gcc -pthread -o barista_waiter barista_waiter.c
```

**Run:**
```bash
./barista_waiter
```

Demonstrates barista (producer) and waiter (consumer) with mutex/condition variable synchronization.

---

## Q5: Exam System

**Build:**
```bash
cd exam_system
gcc -o server server.c -pthread
gcc -o client client.c
```

**Run server:**
```bash
./server
```

**Run client (another terminal):**
```bash
./client
```

Valid usernames: alice, bob, charlie, diana, student1-4

---

## Requirements

- GCC or Clang compiler
- Python 3.x with development headers
- POSIX threads support
- Linux or macOS

---

## Notes

- Assembly code written for ARM64
- All programs tested on macOS
- C extension uses Python C API
- Socket programming uses TCP
