# Security policy

## No warranty, no responsibility

This is a research project, provided **"as is", without warranty of any kind**, express or implied, including merchantability,
fitness for a particular purpose and non-infringement. To the fullest extent the law allows, the authors and contributors accept
**no responsibility or liability** for any damage, loss or claim that comes from it or its use. That includes damaged or unusable
boards, lost firmware or data, worn-out flash, security incidents and the failure of anything connected to it.

**You use it entirely at your own risk.** Do not use it in products, or in medical, automotive, industrial, safety or security
systems.

## Known to be insecure

These are properties of the design, not vulnerabilities to report:

- root has no password, and every program runs as root
- there is no MMU: any program can read and overwrite the kernel and all other programs
- secure boot and flash encryption are not used: whoever holds the board can read and replace everything
- the kernel is configured for size and boot speed; hardening options such as the stack protector are off
- there are no security updates. Fixes made to Linux, BusyBox, uClibc-ng or ESP-IDF do not reach this project by themselves

Do not connect it to a network you do not trust, and do not store secrets on it.

## Supported versions

None. At most, the latest state of `main` gets a fix.

## Reporting a vulnerability

Report privately, not in a public issue: use **Security > Report a vulnerability** on GitHub, if it is available for this
repository. Otherwise open an issue that only asks for a private contact, without any details. There is no guaranteed response
time and no bounty.

Report problems in Linux, BusyBox, uClibc-ng or ESP-IDF themselves to those projects.
