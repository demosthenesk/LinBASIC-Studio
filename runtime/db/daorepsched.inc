/* daorepsched.inc - the schedules of LinBASIC's Synchronizer (Phase 53 part 3), included by daorep.inc.
 * MSysSchedule (a replicated table): LocalTransporterId, RemoteTransporterId, Schedule (84 bytes: the 672 quarters of an
 * hour of a week from Sunday 00:00, bit 0x80 the first of a byte), Disabled, TransportType. The Synchronizer whose
 * TransporterId is LocalTransporterId begins an exchange of each replica it manages with the one the other Synchronizer
 * manages when the last quarter of the schedule up to now is later than its last scheduled exchange with it
 * (MSysReplicas.LastScheduledExchange of the partner; at once when there was none). Such an exchange is indirect (FS),
 * of type 0x20004 (both ways, scheduled: 131076 in MSysExchangeLog of both sides, Scheduled True); LastScheduledExchange
 * is then its StartTime (VB6 oracle DEV-53 i2/sch: Replication Manager 4.0's MSREPL40.DLL: the quarter
 * wday * 96 + hour * 4 + minute / 15 of localtime, its bit 0x80 >> (q & 7) of byte q >> 3). lbrdsd -Y calls it in its
 * loop. */

static time_t sched_time(const char *t)         /* a date of the database as time_t (local), 0 if none */
{
    vb_date d;
    if (!t || !*t || !jet_text_date(t, (int)strlen(t), &d)) return 0;
    struct tm tm;
    memset(&tm, 0, sizeof tm);
    tm.tm_year = vb_year(d) - 1900; tm.tm_mon = vb_month(d) - 1; tm.tm_mday = vb_day(d);
    double f = d - floor(d);
    long secs = (long)floor(f * 86400.0 + 0.5);
    tm.tm_hour = (int)(secs / 3600); tm.tm_min = (int)(secs / 60 % 60); tm.tm_sec = (int)(secs % 60);
    tm.tm_isdst = -1;
    return mktime(&tm);
}

/* the start of the last quarter of the schedule up to now (0: none in it) */
static time_t sched_last(const unsigned char *b, int n, time_t now)
{
    struct tm tm;
#ifdef _WIN32
    struct tm *lt = localtime(&now);
    if (!lt) return 0;
    tm = *lt;
#else
    localtime_r(&now, &tm);
#endif
    int q = tm.tm_wday * 96 + tm.tm_hour * 4 + tm.tm_min / 15;
    time_t qstart = now - (tm.tm_min % 15) * 60 - tm.tm_sec;
    for (int k = 0; k < 672; k++) {
        int j = ((q - k) % 672 + 672) % 672;
        if (b && (j >> 3) < n && (b[j >> 3] & (0x80 >> (j & 7)))) return qstart - (time_t)k * 900;
    }
    return 0;
}

int dao_rep_sched(const char **paths, int n)
{
    static time_t last;
    time_t now = time(0);
    if (last && now - last < 10) return 0;      /* (looked at every 10 seconds) */
    last = now;
    repsync me;
    if (rep_own_sync(&me)) return -1;
    int done = 0;
    for (int i = 0; i < n; i++) {
        vbobj o = db_open((dws *)vb_oid(dao_workspace0()), paths[i], 0, 0, "");
        if (!o) { if (vb_errpend) vb_err_clear_pending(); continue; }
        ddb *d = (ddb *)vb_oid(o);
        vb_oaddref(o);
        sqlite3 *s = d->db;
        repinfo ri;
        rep_info(s, &ri);
        if (ri.on && !rep_is_v3(s) && rhas_table(s, "MSysSchedule")) {
            /* the partners due: their Synchronizers' names */
            char **due = 0; int nd = 0;
            sqlite3_stmt *st = rep_q(s, "SELECT RemoteTransporterId, Schedule FROM main.MSysSchedule WHERE LocalTransporterId = %Q "
                                        "COLLATE NOCASE AND IFNULL(Disabled, 0) = 0", me.id);
            while (st && sqlite3_step(st) == SQLITE_ROW) {
                char rid[40];
                rep_guid_norm((const char *)sqlite3_column_text(st, 0), rid);
                time_t slot = sched_last((const unsigned char *)sqlite3_column_blob(st, 1), sqlite3_column_bytes(st, 1), now);
                if (!slot) continue;
                char *lse = rep_text(s, "SELECT LastScheduledExchange FROM main.MSysReplicas WHERE TransporterId = %Q COLLATE NOCASE "
                                        "AND ReplicaId <> %Q ORDER BY IFNULL(LastExchange, '') DESC LIMIT 1", rid, ri.id);
                time_t lt = sched_time(lse);
                free(lse);
                if (lt >= slot) continue;
                char *nm = rep_text(s, "SELECT TransporterDescription FROM main.MSysTranspAddress WHERE TransporterId = %Q COLLATE NOCASE", rid);
                if (nm && *nm) { due = realloc(due, sizeof(char *) * (size_t)(nd + 1)); due[nd++] = nm; } else free(nm);
            }
            sqlite3_finalize(st);
            for (int k = 0; k < nd; k++) {
                rm_sched = 1;
                if (rep_sync_indirect(d, due[k], 4)) fprintf(stderr, "lbrdsd: the scheduled exchange with '%s' failed\n", due[k]);
                rm_sched = 0;
                if (vb_errpend) vb_err_clear_pending();
                done++;
                free(due[k]);
            }
            free(due);
        }
        db_close(d);
        vb_orelease(o);
        if (vb_errpend) vb_err_clear_pending();
    }
    return done;
}
