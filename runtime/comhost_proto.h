/* comhost_proto.h - the messages between a program of LinBASIC Studio on Linux and lbcomhost.exe, its COM host in
 * Wine (Phase 15.6). Both sides read and write them on the pipes of the host (its stdin / stdout), little endian:
 *
 *   u32 size of what follows, u8 type, then the payload of the type
 *
 * The program asks (CREATE, GETOBJ, INVOKE, ENUM, ADVISE, UNADVISE, QI) and waits for RET or ERR; while it waits, the
 * host may ask it in turn (EVENT: an event of an object it advised; CALL: COM calls an object of the program it was
 * given), and those are answered with RET / ERR the same way: both sides serve the other's requests while they
 * wait, so calls can nest (an event procedure that uses the object again). RELEASE, FREE and BYE have no answer.
 *
 * A Variant: u16 vt, then
 *   VT_EMPTY VT_NULL: nothing; VT_I2 VT_BOOL: i16; VT_I4 VT_ERROR: i32; VT_UI1: u8; VT_R4: f32; VT_R8 VT_DATE: f64;
 *   VT_CY: i64; VT_DECIMAL: its 16 bytes (as DECIMAL); VT_BSTR: u32 bytes, UTF-16;
 *   VT_DISPATCH: u8 owner (0 the host's object, 1 the program's, 2 Nothing), u32 id, and for the host's a string
 *     (its TypeName; empty from the program);
 *   VT_ARRAY | t: u8 dims, per dimension (the first first) i32 lower bound and u32 count, then the elements as
 *     Variants in the order of memory (the first dimension changes first, as VB and SAFEARRAY keep them).
 * A string (names, texts): u32 bytes, UTF-8.
 *
 * Lifetimes: each side counts how many times it sent each of its objects; the other side keeps one object for an id
 * and, when it lets it go, says how many times it received it (RELEASE, FREE): the object goes when the counts
 * meet, so an id on its way while the other lets it go stays valid.
 * Copyright (C) 2026 Demosthenes Koptsis. GPL-3.0-or-later with the LinBASIC runtime exception. */
#ifndef COMHOST_PROTO_H
#define COMHOST_PROTO_H

enum {
    CH_CREATE = 1,      /* str progid ("{CLSID}" too), str server                 -> RET (an object) | ERR */
    CH_GETOBJ = 2,      /* str path, u8 has_path, str class, u8 has_class         -> RET | ERR */
    CH_INVOKE = 3,      /* u32 id, str name, u8 kind, u32 argc, Variant[argc] [, u32 nnamed, str names[nnamed]: the
                           last nnamed arguments are named]                      -> RET value, u32 n, Variant[n] */
    CH_RELEASE = 4,     /* u32 id, u32 times received (no answer) */
    CH_ENUM = 5,        /* u32 id                                 -> RET Empty, u32 n, Variant[n] (the items) | ERR */
    CH_ADVISE = 6,      /* u32 id, str IID of the source ("": its default): its events from now on (EVENT) -> RET */
    CH_UNADVISE = 7,    /* u32 id                                                  -> RET */
    CH_EVENT = 8,       /* host: u32 id, str name, i32 DISPID, u32 argc, Variant[argc] -> RET (u32 n, Variant[n]: ByRef) */
    CH_CALL = 9,        /* host: u32 program's id, str name, u8 kind, u32 argc, Variant[argc] -> as INVOKE */
    CH_FREE = 10,       /* host: u32 program's id, u32 times received: COM let it go (no answer) */
    CH_QI = 11,         /* u32 id, str IID: TypeOf x Is Lib.IFace                  -> RET Boolean */
    CH_REGACTIVE = 12,  /* Variant (the program's object), str CLSID, u32 flags: RegisterActiveObject in the running object
                           table of Wine, where GetActiveObject (GETOBJ "{CLSID}") of another program finds it
                                                                          -> RET i32 (its number) | ERR */
    CH_REVOKE = 13,     /* u32 its number: RevokeActiveObject                     -> RET */
    CH_PICBITS = 14,    /* u32 id: the pixels of a StdPicture (picbits.h)  -> RET Long(): w, h, w * h ARGB | RET Empty */
    CH_RET = 20,        /* Variant value, u32 n, Variant[n] (the arguments after the call: ByRef; vt 0xFFFF alone:
                           this one did not change, or did not go ByRef) */
    CH_ERR = 21,        /* i32 HRESULT, i32 VB error number (0: from the HRESULT; -1: CREATE of a class that is not
                           registered), str source, str description, str the system's text of the HRESULT */
    CH_BYE = 30         /* the program ends (no answer) */
};
/* kind of INVOKE / CALL: as vb_member (VBM_*): 1 method, 2 get, 4 let, 8 set */

#endif
