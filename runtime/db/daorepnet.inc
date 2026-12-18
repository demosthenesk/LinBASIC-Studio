/* daorepnet.inc - the indirect and Internet exchanges of a replica set (Phase 53), included by daorep.inc.
 * Copyright (C) 2026 Demosthenes Koptsis.
 * GPL-3.0-or-later WITH the LinBASIC Studio Runtime Library Exception (RUNTIME-EXCEPTION). */

/* Synchronize address, dbRepSyncInternet (+ the exchange): an address of the Internet of a replica a Synchronizer
 * manages ("http://server/folder/file.mdb"); without a Synchronizer Jet answers 3685 (VB6 oracle DEV-53 p1) */
static int rep_sync_internet(ddb *d, const char *addr, int type)
{
    (void)d; (void)type;
    if (!addr || strncasecmp(addr, "http://", 7)) {
        dao_raise(3685, "DAO.Database", "Invalid HTTP address.");
        return -1;
    }
    dao_raise(3685, "DAO.Database", "Invalid HTTP address.");
    return -1;
}

/* (Synchronize with jrSyncModeIndirect: daorepmsg.inc) */
