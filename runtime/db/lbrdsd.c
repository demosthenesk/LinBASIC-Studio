/* lbrdsd.c - a server of Remote Data Services (the RDS Transport Protocol of msadcs.dll: /msadc/msadcs.dll/
 * RDSServer.DataFactory.Query ..., AdvancedDataFactory.Execute / Synchronize) over the ADO of LinBASIC Studio:
 * the RDS.DataControl and RDS.DataSpace of programs (LinBASIC's or VB6's) query and change its databases.
 *   lbrdsd [-a ADDRESS] [-p PORT] [-s HTTPSPORT -c CERT.pem [-k KEY.pem]] [-m CLIENTFOLDER=FOLDER]...
 *          [-i INIFOLDER] [-S] [-o PROGID]... [-q]
 *     port 80 by default; -s: https (Phase 51); -m: a folder of the clients' connection strings (Data Source=
 *     C:\data\x.mdb) is this folder here (-m 'C:\data=/srv/data'); -i: the folder of msdfmap.ini (MSDFMAP.Handler);
 *     -S: the safe mode (a handler for every call); -o: a business object (lbvc --rdsd makes a server with them);
 *     -q: no log on stderr (runtime/db/rds.inc: rds_main)
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbdb.h"

int rds_main(int argc, char **argv);
int dao_rep_serve(const char **paths, int n);
int dao_rep_inet_serve(const char **paths, int n, const char *addr, int port);
int dao_rep_sched(const char **paths, int n);
void jl_sleep(long ms);

/* lbrdsd -Y [-1] [-w PORT [-a ADDRESS]] REPLICA.mdb...: LinBASIC's Synchronizer (Phase 53 part 2, 3) - the indirect
 * exchanges the Synchronizers of others begin with the replicas it manages, through its dropbox (LINBASIC_SYNCHRONIZER,
 * LINBASIC_DROPBOX, LINBASIC_UNCMAP: runtime/db/daorepmsg.inc), the exchanges of their schedules (MSysSchedule,
 * daorepsched.inc); -w: an Internet Synchronizer too (the clients' Synchronize "http://...", dbRepSyncInternet: HTTP on
 * PORT, the dropbox's alias LINBASIC_INET_DROPBOX, the scripts' LINBASIC_INET_SCRIPTS, its address in the replicas
 * LINBASIC_INET_ADDRESS: runtime/db/daorepnet.inc); -1: one pass */
static int sync_main(int argc, char **argv)
{
    int once = 0, k = 2, port = 0;
    const char *addr = 0;
    for (; k < argc && argv[k][0] == '-'; k++) {
        if (!strcmp(argv[k], "-1")) once = 1;
        else if (!strcmp(argv[k], "-w") && k + 1 < argc) port = atoi(argv[++k]);
        else if (!strcmp(argv[k], "-a") && k + 1 < argc) addr = argv[++k];
    }
    if (k >= argc) { fputs("lbrdsd -Y [-1] [-w PORT [-a ADDRESS]] REPLICA.mdb...\n", stderr); return 2; }
    if (port > 0) {
        int r = dao_rep_inet_serve((const char **)(argv + k), argc - k, addr, port);
        if (r == -1) fputs("lbrdsd: LINBASIC_SYNCHRONIZER and LINBASIC_DROPBOX are not set\n", stderr);
        return r ? 1 : 0;
    }
    for (;;) {
        int n = dao_rep_serve((const char **)(argv + k), argc - k);
        if (n < 0) { fputs("lbrdsd: LINBASIC_SYNCHRONIZER and LINBASIC_DROPBOX are not set\n", stderr); return 1; }
        dao_rep_sched((const char **)(argv + k), argc - k);
        if (once) return 0;
        jl_sleep(1000);
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "-Y")) return sync_main(argc, argv);
    return rds_main(argc, argv);
}
