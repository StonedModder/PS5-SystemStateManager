/* SPDX-License-Identifier: GPL-3.0-or-later
 * SystemStateManager - small PS5 payload-side system state helper library.
 */
#ifndef SYSTEM_STATE_MANAGER_H
#define SYSTEM_STATE_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

#define SYSTEM_STATE_MANAGER_BUILD_TAG \
    "SystemStateManager shutdown_type2 rest_stmgr0 cdioceject 2026-05-25"

/* Observed ShellCore shutdown request reason values. */
#define SYSTEM_STATE_MANAGER_SHUTDOWN_TYPE_REST_MODE  1
#define SYSTEM_STATE_MANAGER_SHUTDOWN_TYPE_POWER_OFF  2

typedef struct SystemStateManagerEjectResult {
    int result;
    int open_errno;
    int allow_result;
    int allow_errno;
    int eject_result;
    int eject_errno;
    const char *device_path;
} SystemStateManagerEjectResult;

const char *SystemStateManager_BuildTag(void);

int SystemStateManager_Reboot(void);
int SystemStateManager_Shutdown(void);
int SystemStateManager_RestMode(void);
int SystemStateManager_EjectDisc(void);
int SystemStateManager_EjectDiscDetailed(SystemStateManagerEjectResult *out);

#ifdef __cplusplus
}
#endif

#endif
