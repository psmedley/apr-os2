/* Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.
 * The ASF licenses this file to You under the Apache License, Version 2.0
 * (the "License"); you may not use this file except in compliance with
 * the License.  You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "apr_arch_networkio.h"
#include "apr_network_io.h"
#include "apr_portable.h"
#include "apr_general.h"
#include "apr_lib.h"

static int os2_socket_init(int, int ,int);

int (*apr_os2_socket)(int, int, int) = os2_socket_init;
int (*apr_os2_select)(int *, int, int, int, long) = NULL;
int (*apr_os2_sock_errno)() = NULL;
int (*apr_os2_accept)(int, struct sockaddr *, int *) = NULL;
int (*apr_os2_bind)(int, struct sockaddr *, int) = NULL;
int (*apr_os2_connect)(int, struct sockaddr *, int) = NULL;
int (*apr_os2_getpeername)(int, struct sockaddr *, int *) = NULL;
int (*apr_os2_getsockname)(int, struct sockaddr *, int *) = NULL;
int (*apr_os2_getsockopt)(int, int, int, char *, int *) = NULL;
int (*apr_os2_ioctl)(int, int, caddr_t, int) = NULL;
int (*apr_os2_listen)(int, int) = NULL;
int (*apr_os2_recv)(int, char *, int, int) = NULL;
int (*apr_os2_send)(int, const char *, int, int) = NULL;
int (*apr_os2_setsockopt)(int, int, int, const char *, int) = NULL;
int (*apr_os2_shutdown)(int, int) = NULL;
int (*apr_os2_soclose)(int) = NULL;
int (*apr_os2_writev)(int, struct iovec *, int) = NULL;
int (*apr_os2_sendto)(int, const char *, int, int, const struct sockaddr *, int);
int (*apr_os2_recvfrom)(int, char *, int, int, struct sockaddr *, int *);


#ifdef TCPV40HDRS
static HMODULE hSO32DLL;

static int os2_fn_link()
{
    DosEnterCritSec(); /* Stop two threads doing this at the same time */

    if (apr_os2_socket == os2_socket_init) {
        ULONG rc;
        char errorstr[200];
        int (*pfn_socket)(int, int, int) = NULL;

        rc = DosLoadModule(errorstr, sizeof(errorstr), "SO32DLL", &hSO32DLL);

        if (rc) {
            DosExitCritSec();
            return APR_OS2_STATUS(rc);
        }

        rc = DosQueryProcAddr(hSO32DLL, 0, "SOCKET", (PFN *)&pfn_socket);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "SELECT", (PFN *)&apr_os2_select);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "SOCK_ERRNO", (PFN *)&apr_os2_sock_errno);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "ACCEPT", (PFN *)&apr_os2_accept);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "BIND", (PFN *)&apr_os2_bind);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "CONNECT", (PFN *)&apr_os2_connect);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "GETPEERNAME", (PFN *)&apr_os2_getpeername);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "GETSOCKNAME", (PFN *)&apr_os2_getsockname);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "GETSOCKOPT", (PFN *)&apr_os2_getsockopt);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "IOCTL", (PFN *)&apr_os2_ioctl);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "LISTEN", (PFN *)&apr_os2_listen);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "RECV", (PFN *) &apr_os2_recv);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "SEND", (PFN *)&apr_os2_send);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "SETSOCKOPT", (PFN *)&apr_os2_setsockopt);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "SHUTDOWN", (PFN *)&apr_os2_shutdown);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "SOCLOSE", (PFN *)&apr_os2_soclose);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "WRITEV", (PFN *)&apr_os2_writev);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "SENDTO", (PFN *)&apr_os2_sendto);

        if (!rc)
            rc = DosQueryProcAddr(hSO32DLL, 0, "RECVFROM", (PFN *)&apr_os2_recvfrom);

        if (rc) {
            DosExitCritSec();
            return APR_OS2_STATUS(rc);
        }

        /* Publish SOCKET last: until every entry point is resolved,
         * apr_os2_socket must keep pointing at os2_socket_init.
         */
        apr_os2_socket = pfn_socket;
    }

    DosExitCritSec();
    return APR_SUCCESS;
}
#else
static HMODULE hTCPIP32;

static int os2_fn_link()
{
    DosEnterCritSec(); /* Stop two threads doing this at the same time */

    if (apr_os2_socket == os2_socket_init) {
        ULONG rc;
        char errorstr[200];
        int (*pfn_socket)(int, int, int) = NULL;

        rc = DosLoadModule(errorstr, sizeof(errorstr), "TCPIP32", &hTCPIP32);

        if (rc) {
            DosExitCritSec();
            return APR_OS2_STATUS(rc);
        }

        rc = DosQueryProcAddr(hTCPIP32, 0, "SOCKET", (PFN *)&pfn_socket);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "OS2_SELECT", (PFN *)&apr_os2_select);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "SOCK_ERRNO", (PFN *)&apr_os2_sock_errno);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "ACCEPT", (PFN *)&apr_os2_accept);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "BIND", (PFN *)&apr_os2_bind);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "CONNECT", (PFN *)&apr_os2_connect);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "GETPEERNAME", (PFN *)&apr_os2_getpeername);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "GETSOCKNAME", (PFN *)&apr_os2_getsockname);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "GETSOCKOPT", (PFN *)&apr_os2_getsockopt);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "IOCTL", (PFN *)&apr_os2_ioctl);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "LISTEN", (PFN *)&apr_os2_listen);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "RECV", (PFN *)&apr_os2_recv);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "SEND", (PFN *)&apr_os2_send);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "SETSOCKOPT", (PFN *)&apr_os2_setsockopt);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "SHUTDOWN", (PFN *)&apr_os2_shutdown);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "SOCLOSE", (PFN *)&apr_os2_soclose);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "WRITEV", (PFN *)&apr_os2_writev);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "SENDTO", (PFN *)&apr_os2_sendto);

        if (!rc)
            rc = DosQueryProcAddr(hTCPIP32, 0, "RECVFROM", (PFN *)&apr_os2_recvfrom);

        if (rc) {
            DosExitCritSec();
            return APR_OS2_STATUS(rc);
        }

        /* Publish SOCKET last: until every entry point is resolved,
         * apr_os2_socket must keep pointing at os2_socket_init.
         */
        apr_os2_socket = pfn_socket;
    }

    DosExitCritSec();
    return APR_SUCCESS;
}
#endif
static int os2_sock_errno_stub(void)
{
    /* TCP/IP stack DLL could not be loaded */
    return SOCEOS2ERR;
}

static int os2_socket_init(int domain, int type, int protocol)
{
    int rc = os2_fn_link();
    if (rc == APR_SUCCESS)
        return apr_os2_socket(domain, type, protocol);

    /* Callers test for a negative descriptor and then call sock_errno(),
     * so never return the (positive) APR status as a "socket".
     */
    if (apr_os2_sock_errno == NULL)
        apr_os2_sock_errno = os2_sock_errno_stub;
    return -1;
}
