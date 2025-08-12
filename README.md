# Zombie Killer – Bounded Buffer Producer Consumer (CSE 330 Bonus Project)

## 📌 Overview
This Linux kernel module implements a **Zombie Killer** system using the **bounded buffer producer-consumer model**.  
It scans for zombie processes belonging to a given test user and eliminates them by killing their parent processes.  
The project is based on **Project 3’s kernel module** and extends it with multi-threading and a shared buffer.

---

## 🎯 Features
- **Producer Thread**:
  - Continuously scans for zombie processes belonging to the specified UID.
  - Logs every zombie detected with its PID and parent PID.
  - Sleeps for 250ms between scans to prevent CPU overuse.
- **Consumer Threads**:
  - Retrieve zombie process task_struct pointers from a shared bounded buffer.
  - Kill the parent process to remove the zombie from the system.
  - Log every zombie consumed and removed.
- **Bounded Buffer**:
  - Shared between producer and consumers.
  - Size is configurable via module parameters.
- **Thread Management**:
  - Supports multiple consumer threads.
  - All threads terminate cleanly on module unload.

---

## ⚙️ Module Parameters
| Parameter | Type | Description |
|-----------|------|-------------|
| `prod`    | int  | Number of producer threads (always 1 in this project). |
| `cons`    | int  | Number of consumer threads. |
| `size`    | int  | Size of the shared bounded buffer. |
| `uid`     | int  | UID of the test user whose zombie processes will be targeted. |

---

## 🛠 Technology Stack
- **Language**: C (Linux Kernel Module)
- **Kernel APIs**: `for_each_process`, `task_struct`, `kill_pid`, `EXIT_ZOMBIE`
- **Synchronization**: Mutexes and condition variables for buffer access.
- **Platform**: Tested on Ubuntu with Linux kernel 6.x in a virtual machine.

---

## 🚀 Setup & Usage

### 1. Clone the repository
git clone [https://github.com/YOUR_USERNAME/cse330-zombie-killer.git](https://github.com/kkauserr/zombie-killer-prod-con)
cd cse330-zombie-killer/source_code
2. Build the module
make
3. Load the module
sudo insmod producer_consumer.ko prod=1 cons=10 size=5 uid=1001
4. Check kernel logs
dmesg | tail -n 20
5. Unload the module
sudo rmmod producer_consumer
🧪 Testing
Use the provided grading scripts:
./test_module.sh /path/to/source_code 1 10 5 0 10

Validates:

Correct thread count

All zombie processes killed

No regular processes killed

All kernel threads stopped after unload

📂 Directory Structure
source_code/
├── producer_consumer.c   # Kernel module source
├── Makefile              # Build script
└── README.md             # Project documentation
