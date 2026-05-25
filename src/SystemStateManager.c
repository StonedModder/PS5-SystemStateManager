/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "SystemStateManager.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#include <sys/cdio.h>
#include <sys/ioctl.h>

extern int sceSystemServiceRequestReboot(void);
extern int sceSystemStateMgrEnterStandby(int trigger);
extern int sceShellCoreUtilRequestShutdown(int type);

const char *
SystemStateManager_BuildTag(void)
{
    return SYSTEM_STATE_MANAGER_BUILD_TAG;
}

int
SystemStateManager_Reboot(void)
{
    return sceSystemServiceRequestReboot();
}

int
SystemStateManager_Shutdown(void)
{
    return sceShellCoreUtilRequestShutdown(
        SYSTEM_STATE_MANAGER_SHUTDOWN_TYPE_POWER_OFF);
}

int
SystemStateManager_RestMode(void)
{
    return sceSystemStateMgrEnterStandby(0);
}

int
SystemStateManager_EjectDiscDetailed(SystemStateManagerEjectResult *out)
{
    static const char *paths[] = { "/dev/cd0", "/dev/cd1" };
    SystemStateManagerEjectResult local;

    memset(&local, 0, sizeof(local));
    local.result = -1;
    local.allow_result = -1;
    local.eject_result = -1;

    for (unsigned int i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
        int fd = open(paths[i], O_RDONLY | O_NONBLOCK);
        local.device_path = paths[i];

        if (fd < 0) {
            local.open_errno = errno;
            continue;
        }

        local.allow_result = ioctl(fd, CDIOCALLOW);
        local.allow_errno = errno;
        local.eject_result = ioctl(fd, CDIOCEJECT);
        local.eject_errno = errno;
        close(fd);

        if (local.eject_result == 0) {
            local.result = 0;
            if (out) *out = local;
            return 0;
        }

        if (out) *out = local;
        errno = local.eject_errno;
        return -1;
    }

    if (out) *out = local;
    errno = local.open_errno;
    return -1;
}

int
SystemStateManager_EjectDisc(void)
{
    return SystemStateManager_EjectDiscDetailed(0);
}
