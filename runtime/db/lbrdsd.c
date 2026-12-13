/* lbrdsd.c - a server of Remote Data Services (the RDS Transport Protocol of msadcs.dll: /msadc/msadcs.dll/
 * RDSServer.DataFactory.Query ..., AdvancedDataFactory.Execute / Synchronize) over the ADO of LinBASIC Studio:
 * the RDS.DataControl and RDS.DataSpace of programs (LinBASIC's or VB6's) query and change its databases.
 *   lbrdsd [-a ADDRESS] [-p PORT] [-m CLIENTFOLDER=FOLDER]... [-q]
 *     port 80 by default; -m: a folder of the clients' connection strings (Data Source=C:\data\x.mdb) is this
 *     folder here (-m 'C:\data=/srv/data'); -q: no log on stderr
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */
#include "vbdb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

int rds_serve(const char *addr, int port, volatile int *stop, FILE *log);
void rds_map(const char *from, const char *to);
static volatile int stop;
static void on_signal(int s) { (void)s; stop = 1; }

int main(int argc, char **argv)
{
    const char *addr = 0;
    int port = 80, quiet = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-p") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-a") && i + 1 < argc) addr = argv[++i];
        else if (!strcmp(argv[i], "-q")) quiet = 1;
        else if (!strcmp(argv[i], "-m") && i + 1 < argc && strchr(argv[i + 1], '=')) {
            char *m = strdup(argv[++i]), *eq = strchr(m, '=');
            *eq = 0;
            rds_map(m, eq + 1);
            free(m);
        } else { fprintf(stderr, "usage: lbrdsd [-a ADDRESS] [-p PORT] [-m CLIENTFOLDER=FOLDER]... [-q]\n"); return 2; }
    }
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
#ifdef SIGPIPE
    signal(SIGPIPE, SIG_IGN);
#endif
    if (rds_serve(addr, port, &stop, quiet ? 0 : stderr)) { perror("lbrdsd"); return 1; }
    return 0;
}
