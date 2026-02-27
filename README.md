# CS 225 PROJECT - INTRODCUTION TO OPERATING SYSTEMS
## Introduction 
- This is the CS 225 project, given by Dr. Derrick Ntalasha.
- We are supposed to create a mini operating system for a Smart Emergency Response Centre. 
- You are required to design, implement, and demonstrate a C-based software application that simulates a Mini Operating System for the Smart Emergency Response Center. 

## 👥 GROUP MEMBERS
| Name | Role | Contact |
|------|------|---------|
| Peter Simpanzye | N/A | 0960598427 |
| Bethrick Chipili | N/A | 0979128044 |
| Joshua Ngala | N/A | 0973637213 |
| Janety Mukuka | N/A | 0772148381 |

## SYSTEM REQUIREMENTS
### OS Components to Implement (At least 4)
#### 1. Process Management 
- Create, execute, suspend, and terminate processes using C
- Rerpesent process states (New, Ready, Running, Waiting, Terminated)
- Maintain a Process Control Block (PCB) structure 
#### 2. CPU Scheduling 
- Implement and compare at least two(2) scheduling algorithms 
- - First Come First Serve (FCFS)
- - Shortest Job First (SJF)
- - Priority Scheduling (Emergency level - based)
- - Round Robin 
- Display scheduling metrics
- - Waiting time 
- - Turnaround 
- - CPU utilization 
#### 3. Memory Management 
- Simulate momery allocation 
- - First Fit / Best Fit / Worst Fit 
- - Paging (optional bonus)
- Track memory usage fragamentation 
#### 4. Inter - Process Communication (ICP)
- Implement ICP usage:
- - Pipes 
- - Message queues 
- - Shared memory 
- Demonstrate coordination between emergency processes 
#### 5. Deadlock Handling 
- Simulate resource allocation (e.g. communication channels, vehicles)
- Implement deadlock prevention, detection, or avoidance (Banker's Alogorithm)
#### 6. File Management 
- Log emergency events and system decisions to files 
- Implement basic file read/ write operations in C

### Application Contraints 
- Programming Language: C (Mandatory)
- Environment: Linux or UNIX - based system recommended 
- Libraries: Standard C libraries and POSIX system calls 
- Interface: Console - based menu system (clear and interactive)

### Functional Expectations 
The application should allow a user to: 
- Create emergency tasks with different priorities and resource needs
- Select a CPU scheduling algorithm 
- Observe how tasks are scheduled and executed 
- View system status (process table, memory usage, resource allocation)
- Detect and handle deadlocks 
- View system logs stored in files 

### Deliverables 
- C Source Code (well - commented and modular)
- Executable Program 
- Technical Report (8 - 12 pages) including:
- - Problem analysis and scenario mapping 
- - System architecture and data structures 
- - Algorithm implementation 
- - Screenshots of execution 
- - Challenges, limitations, and improvements 
- Live demonstration / Presentation 


### Due Date
- End of Term Two