# OS AoL - Dynammic Quantum Scheduling

## Group Members
- Jason Nicholas Rahardjo (2802411411)
-
-
-
-

## Project Structure
- main.c     ->  main c file that coordinates all process creation and execution
- processes/ ->  directory containing all the process functions (CPU bound, I/O, and mixed)
- scheduler/ ->  scheduler directory containing the scheduling logic
- Makefile   ->  a makefile to make it easier to compile everything at once


The scheduler/ directory is divided into four modules based on their purpose:
- `process.c` and `process.h` handle process creation, initialization, suspension, resumption, quantum execution, and process CPU time and state tracking.
- `cpu_stats.c` and `cpu_stats.h` read system-wide CPU statistics and calculate CPU utilization.
- `monitor.c` and `monitor.h` format and write the scheduling dashboard to `monitor.txt`.
- `scheduler.c` and `scheduler.h` contain the Round Robin and DQTS scheduling algorithms, quantum constants, and dynamic quantum adjustment.

Note : the header files are used to declare the functions and types needed by other files

## How to run the Makefile
1. type 'make' to compile
2. type './OS_Project' to run the compiled program
3. type 'watch -n 0.05 cat monitor.txt' to see the dashboard (Note : you can change 0.05 to any number you want, it just determines the interval between monitor.txt reads)


## Current progress
1. CPU bound process 'done'
2. I/O bound process 'done'
3. Mixed process 'done'
4. Process creation using fork 'done'
5. Reusable process creation function 'done'
6. Process state management 'done'
7. Make the baseline round robin scheduling algorithm 'done'
8. Implement the Dynammic Time Quantum System 'done'
9. Realtime scheduling display 'done'
10. Evaluation of the 2 scheduling algorithms

Note: I added a min and max limit to the DQTS quantum, since it may reach too high of a quantum when CPU Utilization is consistently low


