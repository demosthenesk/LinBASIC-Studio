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

int main(int argc, char **argv)
{
    return rds_main(argc, argv);
}
