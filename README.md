#  RAID Structure implementation for a multithreaded, time-sharing kernel for RISC-V ISA

The goal of this project is to implement a part of the disk organization system. The system for disk organization should ensure the implementation of RAID structures. In the system, multiple drives are treated as one large logical drive for enhanced performance and to increase resistance to failures. Also, to implement the possibility of a failed disk during system operation and failure recovery. This project was a part of the Operating Systems 2 curriculum. 

## Introduction

### Project - user app relationship 

The required subsystems should be implemented in the C language. The user application, which contains the test examples, translates independently into a console program. A feature will also be present in a given main application. The user application will create several processes using the system call ```fork```. The user application accesses the operating system services only through system service calls.

### Development environment

A detailed description of the xv6 operating system can be found in the book (accessed: 9/11/2023). Used Linux Ubuntu Environment with CLion as the recommended IDE. 
https://pdos.csail.mit.edu/6.S081/2023/xv6/book-riscv-rev3.pdf

## System Setup

The operating system can be started with an arbitrary number of disks and an arbitrary size. When creating the operating system, the number of disks is set in the make file, and their size. The maximum number of disks in the system is 8 (emulator limit). **One disc xv6 is used to host user programs** (disk access protocol is not required change in the solution), while the other disks are used for the RAID structure. All disks located in a RAID structure are the same size.


### Page replacement disk

To replace pages, we are provided with functions that allow
accesses paging disks. The operations provided are:
- Write one (and only one) block to the disk; the sequence number of the disk (number from 1 to 7) is set,
sequence number of the block (blocks are numbered starting from 0); enrollment data is read from
of the given place in the memory (the memory is not deallocated in the function);

- Reading one (and only one) block to disk; the serial number of the disc is specified (number from 1 to
7), the sequence number of the block is set (blocks are numbered starting from 0); data is written to
given memory location (memory is not allocated in the function);

**The transfer is done using interrupts**. During the duration of the transfer operation, there may be interruptions
allowed. The operation is blocking until the transfer is complete.


Declarations of disk access functions in C are provided in the ```defs.h``` header, and the implementation is in the ```virtio_disk.c``` file:
```
void write_block(int diskn, int blkn, uchar* data);

void read_block(int diskn, int blkn, uchar* data);
```
### RAID structures

The goal of the project is to provide variants of the RAID structure and the  functioning of the RAID structure accessed by multiple concurrent processes. All system calls related to the RAID structure should be safe for access from multiple concurrent processes. The operating system should use all available disks to implement the RAID structure. The following variants need to be supported: **RAID0, RAID1, RAID0+1, RAID4, and RAID5**. 
A RAID structure should have the following system calls:

- Initialization of the RAID structure; a variant of the RAID structure is specified; this operation, in addition to initializing data structures in memory, also writes permanent information on disks so that between two operating system starts, all data from the RAID structure is not lost;

- Write one (and only one) block to the disk, serial number of the block (blocks are numbered starting from 0); the data to be written is read from the specified place in the memory (the memory is not deallocated in the function);

- Reading one (and only one) block to disk; the sequence number of the block is specified (blocks are numbered starting from 0); data is written to a given place in memory (memory is not allocated in the function);

- Marking one disk as broken; the sequence number of the disk (number from 1 to 7) is specified; while the disk is broken, the system should allow the RAID structure to function if it is possible for the given type of RAID structure;

- Marking one disk as repaired; the sequence number of the disk (number from 1 to 7) is specified; the operation has an effect only if the disk that was previously damaged was repaired; the repaired disk does not have any meaningful data, so the system needs to recover the data that was destroyed;
  
- Obtaining information about the RAID structure; the locations where the information about the maximum number of logical blocks that can be used for data storage (not including redundant blocks), the size of the block in bytes and the number of disks in the RAID structure should be placed;

- Erasing the RAID structure; after this operation, the RAID structure can no longer be used
and the data on the disks should no longer be valid; All system calls return a value of 0 on success and a negative error value.

The system call interface for accessing the RAID structure in C is:

```
enum RAID_TYPE {RAID0, RAID1, RAID0_1, RAID4, RAID5};

int init_raid(enum RAID_TYPE raid);

int read_raid(int blkn, uchar* data);

int write_raid(int blkn, uchar* data);

int disk_fail_raid(int diskn);

int disk_repaired_raid(int diskn);

int info_raid(uint *blkn, uint *blks, uint *diskn);

int destroy_raid();
```




