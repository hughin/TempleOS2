# building, running:

Tested on Ubuntu 22.04 (x86-64), building needs a 32-bit gcc, NASM, genisoimage and Bochs emulator (In line with "The Little Book About OS Development" by Erik Helin and Adam Renberg).

#  Dependencies 

```
sudo apt update
sudo apt install -build-essential gcc-multilib nasm genisoimage bochs bochs-sdl bochsbios vgabios
```

# Build & run

```
make run
```

This compiles the kernel, user programs, packs them into a file system image, builds a bootable ISO os.iso and starts it in Bochs. A shell program starts in the Bochs window. 
