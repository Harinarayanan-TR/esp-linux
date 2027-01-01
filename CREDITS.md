# Credits

**Max Filippov** ([jcmvbkbc](https://github.com/jcmvbkbc)) ported Linux to the ESP32 and ESP32-S3. Almost all of
`patches/linux/0001` is his [xtensa-6.16-esp32 branch](https://github.com/jcmvbkbc/linux-xtensa/tree/xtensa-6.16-esp32): 55
commits, squashed here while moving them to 7.4. That flattening also lost the individual commits' authorship, so please look
there for the history. The FDPIC toolchain, the core configuration and the radio firmware are his too.

| Project | Used for |
|---|---|
| [Linux](https://kernel.org) 7.4 | the kernel |
| [BusyBox](https://busybox.net) 1.37.0, with patches from [Buildroot](https://buildroot.org) | shell, init and tools |
| [crosstool-NG](https://github.com/jcmvbkbc/crosstool-NG), [xtensa-dynconfig](https://github.com/jcmvbkbc/xtensa-dynconfig), [config-esp32s3](https://github.com/jcmvbkbc/config-esp32s3) | compiler for Linux programs |
| [uClibc-ng](https://uclibc-ng.org) | C library |
| [ESP-IDF](https://github.com/espressif/esp-idf) 5.5.7, Espressif Systems | boot loader components, bare-metal compiler |
| [cramfs-tools](https://github.com/npitre/cramfs-tools), Nicolas Pitre | XIP root file system |

Developed with the help of Claude (Anthropic).
