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

Note : The processes.h and scheduler.h header files contain function declarations, allowing functions to be accessed across multiple C source files consistently.


## How to run the Makefile
1. type 'make' to compile
2. type './OS_Project' to run the compiled program


## Current progress
1. CPU bound process 'done'
2. I/O bound process 'done'
3. Mixed process 'done'
4. Process creation using fork 'done'
5. Reusable process creation function 'done'
6. Process state management
7. Make the baseline round robin scheduling algorithm
8. Implement the Dynammic Time Quantum System
9. Realtime scheduling display