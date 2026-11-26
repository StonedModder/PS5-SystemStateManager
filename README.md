<!-- unleashedapi -->
<p align="center">
  <a href="https://unleashedapi.com/?utm_source=github&utm_medium=readme&utm_campaign=stonedmodder&utm_content=PS5-SystemStateManager">
    <img src="https://raw.githubusercontent.com/StonedModder/unleashedapi/main/assets/banner.png" alt="UnleashedAPI — uncensored OpenAI-compatible AI API. Free to start." width="100%">
  </a><br>
  <a href="https://unleashedapi.com/?utm_source=github&utm_medium=readme&utm_campaign=stonedmodder&utm_content=PS5-SystemStateManager"><strong>UnleashedAPI</strong></a> — uncensored OpenAI-compatible models. Free to start, no prompt logging.
</p>

# SystemStateManager - PS5 system state control library

> Drop-in PS5 payload helper library and TCP test server for reboot, shutdown, rest mode, and disc ejection on jailbroken PS5 systems.

SystemStateManager is a small C library plus a reference payload server and PC GUI. It wraps the PS5 system-state calls that were verified during live testing, so other payloads can include one header/source pair instead of redoing the syscall and ioctl research.

```
+----------------------+       TCP 9112       +--------------------------+
| PC GUI / test script  |  ----------------->  | PS5 SystemStateManager  |
| SystemStateManager.py |  <-----------------  | payload server          |
+----------------------+      status/ret       +--------------------------+
                                                   |
                                                   v
                               reboot / shutdown / rest / BD eject
```

## Status

| | |
|--|--|
| TCP control server on port 9112 | Working |
| PC Tk GUI | Working |
| Reboot | Working - `sceSystemServiceRequestReboot()` |
| Rest mode | Working - `sceSystemStateMgrEnterStandby(0)` |
| Disc eject | Working - `/dev/cd0` + `CDIOCALLOW` + `CDIOCEJECT` |
| Shutdown | In test - `sceShellCoreUtilRequestShutdown(2)` |
| Drop-in C library | Ready - `include/SystemStateManager.h` + `src/SystemStateManager.c` |

## How it works

The library exposes four high-level calls:

```c
int SystemStateManager_Reboot(void);
int SystemStateManager_Shutdown(void);
int SystemStateManager_RestMode(void);
int SystemStateManager_EjectDisc(void);
```

Current mappings:

| Library call | PS5 path |
|--------------|----------|
| `SystemStateManager_Reboot()` | `sceSystemServiceRequestReboot()` |
| `SystemStateManager_Shutdown()` | `sceShellCoreUtilRequestShutdown(2)` |
| `SystemStateManager_RestMode()` | `sceSystemStateMgrEnterStandby(0)` |
| `SystemStateManager_EjectDisc()` | open `/dev/cd0`, `CDIOCALLOW`, `CDIOCEJECT` |

The eject path intentionally bypasses ShellCore's `sceShellCoreUtilRequestEjectDevice(0)` because live testing returned `0x80e30005`. The working path is the same style used by BD-EJ: open the Blu-ray device node and issue standard FreeBSD CD ioctls.

## Quick start

You need:

- A jailbroken PS5 with an ELF loader on port `9021`
- `klog` on port `3232` if you want live debug logs
- WSL/Linux with `/opt/ps5-payload-sdk`
- Python 3 on the PC for the GUI

Build:

```bash
export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
cd PS5-SystemStateManager
make
```

Deploy:

```bash
cat SystemStateManager.elf | nc <PS5_IP> 9021
```

Run the GUI:

```bash
python SystemStateManager_gui.py
```

## Drop-in library usage

Copy these two files into another PS5 payload SDK project:

```text
include/SystemStateManager.h
src/SystemStateManager.c
```

Add the source file to your build and link with `libSceSystemService`:

```make
CFLAGS  += -Iinclude
LDFLAGS += -lSceSystemService

my_payload.elf: my_payload.c src/SystemStateManager.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
```

Example:

```c
#include "SystemStateManager.h"

int main(void)
{
    SystemStateManager_EjectDisc();
    return 0;
}
```

For eject diagnostics, use:

```c
SystemStateManagerEjectResult eject;
int ret = SystemStateManager_EjectDiscDetailed(&eject);
```

The result struct reports the device path, open errno, `CDIOCALLOW` result, and `CDIOCEJECT` result.

## TCP protocol

The reference server listens on `9112/tcp`. Commands are ASCII, newline-terminated.

| Command | Effect |
|---------|--------|
| `STATUS` | Returns PID and build tag |
| `REBOOT` | Calls `SystemStateManager_Reboot()` |
| `SHUTDOWN` | Calls `SystemStateManager_Shutdown()` |
| `RESTMODE` | Calls `SystemStateManager_RestMode()` |
| `EJECT` | Calls `SystemStateManager_EjectDiscDetailed()` |
| `QUIT` | Exits the payload server |

Example:

```bash
printf 'STATUS\n' | nc <PS5_IP> 9112
printf 'EJECT\n' | nc <PS5_IP> 9112
```

## Ports

| Port | Purpose |
|------|---------|
| `9021/tcp` | PS5 ELF loader |
| `9112/tcp` | SystemStateManager server |
| `3232/tcp` | klog, optional |

## Known limitations

- When entering shutdown your PS5 will say "entering rest mode" but it is indeed a shutdown, because the next boot will require multiplem power button presses. 
- When entering rest mode, this does not trigger the "entering rest mode" screen which is weird, but this is the real rest mode. Which you can confirm by watching your system's LED fade to orange.

## Acknowledgements

- `ps5-payload-sdk` - toolchain, stubs, and payload runtime
- BD-EJ by SeregonWar - confirmed the direct `/dev/cd0` + `CDIOCEJECT` eject path
- Ghostpad README style by StonedModder - structure inspiration for this project README

## License

GPL-3.0-or-later for the payload C sources. PC-side Python GUI is MIT-friendly, but no separate license file is included yet.
