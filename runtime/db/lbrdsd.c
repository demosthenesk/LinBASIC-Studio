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
void jl_sleep(long ms);

/* lbrdsd -Y [-1] REPLICA.mdb...: LinBASIC's Synchronizer (Phase 53 part 2) - the indirect exchanges the Synchronizers of
 * others begin with the replicas it manages, through its dropbox (LINBASIC_SYNCHRONIZER, LINBASIC_DROPBOX,
 * LINBASIC_UNCMAP: runtime/db/daorepmsg.inc); -1: one pass */
static int sync_main(int argc, char **argv)
{
    int once = 0, k = 2;
    if (k < argc && !strcmp(argv[k], "-1")) { once = 1; k++; }
    if (k >= argc) { fputs("lbrdsd -Y [-1] REPLICA.mdb...\n", stderr); return 2; }
    for (;;) {
        int n = dao_rep_serve((const char **)(argv + k), argc - k);
        if (n < 0) { fputs("lbrdsd: LINBASIC_SYNCHRONIZER and LINBASIC_DROPBOX are not set\n", stderr); return 1; }
        if (once) return 0;
        jl_sleep(1000);
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "-Y")) return sync_main(argc, argv);
    return rds_main(argc, argv);
}
