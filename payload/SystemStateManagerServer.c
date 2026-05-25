/* SPDX-License-Identifier: GPL-3.0-or-later
 * SystemStateManagerServer - PS5 TCP control payload.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <netinet/in.h>
#include <sys/socket.h>

#include <ps5/kernel.h>
#include <ps5/klog.h>

#include "SystemStateManager.h"

#define SSM_LOG(fmt, ...) klog_printf("[SystemStateManager] " fmt, ##__VA_ARGS__)
#define SYSTEM_STATE_MANAGER_PORT 9112

static void
elevate(void)
{
    uint8_t caps[16] = {
        0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
        0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff
    };
    pid_t mypid = getpid();
    kernel_set_ucred_authid(mypid, 0x3800000000010003l);
    kernel_set_ucred_caps(mypid, caps);
}

static void
send_text(int fd, const char *text)
{
    send(fd, text, strlen(text), 0);
}

static void
handle_client(int fd)
{
    char buf[64];
    int pos = 0;

    while (1) {
        char c;
        int n = (int)recv(fd, &c, 1, 0);
        if (n <= 0) break;
        if (c == '\r') continue;
        if (c != '\n') {
            if (pos < (int)sizeof(buf) - 1) buf[pos++] = c;
            continue;
        }

        buf[pos] = '\0';
        pos = 0;

        char resp[256];
        char cmd[32];

        if (sscanf(buf, "%31s", cmd) < 1) {
            send_text(fd, "ERR bad_input\n");
            continue;
        }

        if (strcmp(cmd, "QUIT") == 0) {
            send_text(fd, "OK bye\n");
            close(fd);
            SSM_LOG("QUIT - exiting\n");
            _exit(0);
        }

        if (strcmp(cmd, "STATUS") == 0) {
            SSM_LOG("STATUS pid=%d build=%s\n",
                getpid(), SystemStateManager_BuildTag());
            snprintf(resp, sizeof(resp), "OK pid=%d build=%s\n",
                getpid(), SystemStateManager_BuildTag());
            send_text(fd, resp);
            continue;
        }

        if (strcmp(cmd, "REBOOT") == 0) {
            SSM_LOG("REBOOT: SystemStateManager_Reboot()\n");
            send_text(fd, "OK rebooting\n");
            usleep(200000);
            int ret = SystemStateManager_Reboot();
            SSM_LOG("SystemStateManager_Reboot() ret=0x%x\n", ret);
            continue;
        }

        if (strcmp(cmd, "SHUTDOWN") == 0) {
            SSM_LOG("SHUTDOWN: SystemStateManager_Shutdown()\n");
            send_text(fd, "OK shutting_down\n");
            usleep(200000);
            int ret = SystemStateManager_Shutdown();
            SSM_LOG("SystemStateManager_Shutdown() ret=0x%x\n", ret);
            continue;
        }

        if (strcmp(cmd, "RESTMODE") == 0) {
            SSM_LOG("RESTMODE: SystemStateManager_RestMode()\n");
            send_text(fd, "OK entering_rest_mode\n");
            usleep(200000);
            int ret = SystemStateManager_RestMode();
            SSM_LOG("SystemStateManager_RestMode() ret=0x%x\n", ret);
            continue;
        }

        if (strcmp(cmd, "EJECT") == 0) {
            SystemStateManagerEjectResult eject;
            SSM_LOG("EJECT: SystemStateManager_EjectDiscDetailed()\n");
            int ret = SystemStateManager_EjectDiscDetailed(&eject);
            SSM_LOG("EJECT: path=%s open_errno=%d allow=%d/%d eject=%d/%d\n",
                eject.device_path ? eject.device_path : "(none)",
                eject.open_errno,
                eject.allow_result,
                eject.allow_errno,
                eject.eject_result,
                eject.eject_errno);

            if (ret == 0) {
                send_text(fd, "OK ejected\n");
            } else {
                snprintf(resp, sizeof(resp), "ERR errno=%d path=%s\n",
                    eject.eject_errno ? eject.eject_errno : eject.open_errno,
                    eject.device_path ? eject.device_path : "(none)");
                send_text(fd, resp);
            }
            continue;
        }

        send_text(fd, "ERR unknown_cmd\n");
    }
}

int
main(void)
{
    elevate();

    SSM_LOG("=== start port=%d pid=%d build=%s ===\n",
        SYSTEM_STATE_MANAGER_PORT, getpid(), SystemStateManager_BuildTag());

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) {
        SSM_LOG("socket() failed errno=%d\n", errno);
        return 1;
    }

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = 0;
    addr.sin_port = __builtin_bswap16(SYSTEM_STATE_MANAGER_PORT);

    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        SSM_LOG("bind() failed errno=%d\n", errno);
        close(srv);
        return 1;
    }

    if (listen(srv, 4) < 0) {
        SSM_LOG("listen() failed errno=%d\n", errno);
        close(srv);
        return 1;
    }

    SSM_LOG("listening on port %d\n", SYSTEM_STATE_MANAGER_PORT);

    while (1) {
        int cli = accept(srv, NULL, NULL);
        if (cli < 0) {
            SSM_LOG("accept() errno=%d\n", errno);
            continue;
        }

        SSM_LOG("client connected\n");
        handle_client(cli);
        close(cli);
        SSM_LOG("client disconnected\n");
    }

    close(srv);
    return 0;
}
