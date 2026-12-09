For build instructions, see [BUILD.md](BUILD.md).
This OS was made as a study of OS structure and implementation, based on "The 
Little Book About OS Development" by Erik Helin and Adam Renberg. An OS is the
foundation of a computer system, providing essential functions and managing
system resources securely and efficiently. As such, this simple x86 OS manages
memory, CPU processing, storage, and I/O on a basic level. There's a interactiveshell interface, allowing for the running of applications and viewing files.

Process Management
 - multitasked execution of multiple programs at once
 - Processes can exit, wait for each other, and memory is cleaned on exit
Memory Management
 - Paged memory with a different, mapped address space for each process
 - Physical pages are freed when a process is ended
Protection/Interrupts
 - Global Descriptor Table with segment descriptors for user/kernel memory
 - User/Kernel mode switching, interrupt handling & termination of faulted
   processes
 - Validation of memory access from system calls (no kernel access)
Files:
 - writable in-RAM file system, inodes, subdirectories, with programs/txt files
 - Running of simple compiled .c programs loaded from file system
 - Printing .txt files to the screen
 - shell commands ls[dir], cd, pwd, cat, echo > file, mkdir, rm, rmdir, run
