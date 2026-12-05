/* dx8_shader.inc - the shaders of Direct3D 8 (Phase 20.2; part of dx8.inc): the assembler of D3DX8 (vs.1.0 / 1.1,
 * ps.1.0 - 1.3: the tokens of Direct3D 8, as D3DXAssembleShader makes them), the declarations of the vertices
 * (D3DVSD_*), and the machines that run the tokens - a vertex shader for each vertex (its oPos in clip space to the
 * rasterizer of dx_im.inc), a pixel shader for each pixel in place of the texture stages (ImDev.psfn).
 *
 * The tokens: an instruction (the opcode, D3DSI_COISSUE 0x40000000), a destination (0x80000000 | the type of the
 * register << 28 | the write mask << 16 | _sat 1 << 20 | the shift << 24 | the number), sources (0x80000000 | the
 * type << 28 | the swizzle << 16 | the modifier << 24 | relative 1 << 13 | the number); def: the register, 4 floats */

enum { D8R_TEMP = 0, D8R_INPUT = 1, D8R_CONST = 2, D8R_ADDR = 3, D8R_RASTOUT = 4, D8R_ATTROUT = 5, D8R_TEXOUT = 6 };
struct D8OpInfo { const char *name; int op, nsrc; bool dest; };
static const D8OpInfo d8_opinfo[] = {
    { "nop", 0, 0, false }, { "mov", 1, 1, true }, { "add", 2, 2, true }, { "sub", 3, 2, true }, { "mad", 4, 3, true },
    { "mul", 5, 2, true }, { "rcp", 6, 1, true }, { "rsq", 7, 1, true }, { "dp3", 8, 2, true }, { "dp4", 9, 2, true },
    { "min", 10, 2, true }, { "max", 11, 2, true }, { "slt", 12, 2, true }, { "sge", 13, 2, true }, { "exp", 14, 1, true },
    { "log", 15, 1, true }, { "lit", 16, 1, true }, { "dst", 17, 2, true }, { "lrp", 18, 3, true }, { "frc", 19, 1, true },
    { "m4x4", 20, 2, true }, { "m4x3", 21, 2, true }, { "m3x4", 22, 2, true }, { "m3x3", 23, 2, true }, { "m3x2", 24, 2, true },
    { "texcoord", 64, 0, true }, { "texkill", 65, 0, true }, { "tex", 66, 0, true }, { "texbem", 67, 1, true },
    { "texbeml", 68, 1, true }, { "texreg2ar", 69, 1, true }, { "texreg2gb", 70, 1, true }, { "texm3x2pad", 71, 1, true },
    { "texm3x2tex", 72, 1, true }, { "texm3x3pad", 73, 1, true }, { "texm3x3tex", 74, 1, true }, { "texm3x3diff", 75, 1, true },
    { "texm3x3spec", 76, 2, true }, { "texm3x3vspec", 77, 1, true }, { "expp", 78, 1, true }, { "logp", 79, 1, true },
    { "cnd", 80, 3, true }, { "def", 81, 0, true }, { "texreg2rgb", 82, 1, true }, { "texdp3tex", 83, 1, true },
    { "texm3x2depth", 84, 1, true }, { "texdp3", 85, 1, true }, { "texm3x3", 86, 1, true }, { "texdepth", 87, 0, true },
    { "cmp", 88, 3, true }, { "bem", 89, 2, true },
};
static const D8OpInfo *d8_op_by_name(const QString &n)
{
    for (const auto &o : d8_opinfo) if (n == QLatin1String(o.name)) return &o;
    return nullptr;
}
static const D8OpInfo *d8_op_by_code(int op)
{
    for (const auto &o : d8_opinfo) if (o.op == op) return &o;
    return nullptr;
}

/* ---------------------------------------------------------------- the assembler */
struct D8Asm {
    bool ps = false;
    QString err;
    std::vector<vb_u32> out;
    int line = 1;
    bool fail(const QString &m) { if (err.isEmpty()) err = QString("(%1): error: %2").arg(line).arg(m); return false; }
    /* a register: its type and number (c[a0.x + n]: relative) */
    bool reg(QString r, int *type, int *num, bool *rel)
    {
        *rel = false;
        QString l = r.toLower();
        if (l.startsWith("c[")) {                /* c[a0.x + n], c[n + a0.x], c[a0.x] */
            QString in = l.mid(2); in.chop(in.endsWith(']') ? 1 : 0);
            in.remove(' ');
            int n = 0;
            if (in.contains("a0")) { *rel = true; in.remove("a0.x"); in.remove("a0"); }
            in.remove('+');
            if (!in.isEmpty()) { bool ok; n = in.toInt(&ok); if (!ok) return fail("bad register " + r); }
            *type = D8R_CONST; *num = n;
            return true;
        }
        static const struct { const char *n; int t, base; } fixed[] = {
            { "opos", D8R_RASTOUT, 0 }, { "ofog", D8R_RASTOUT, 1 }, { "opts", D8R_RASTOUT, 2 } };
        for (const auto &f : fixed) if (l == QLatin1String(f.n)) { *type = f.t; *num = f.base; return true; }
        auto num_of = [&](int from, int *n) { bool ok; *n = l.mid(from).toInt(&ok); return ok && !l.mid(from).isEmpty(); };
        if (l.startsWith("od") && num_of(2, num)) { *type = D8R_ATTROUT; return true; }
        if (l.startsWith("ot") && num_of(2, num)) { *type = D8R_TEXOUT; return true; }
        if (l == "a0") { *type = D8R_ADDR; *num = 0; return true; }
        if (l.size() >= 2) {
            int n;
            if (!num_of(1, &n)) return fail("bad register " + r);
            *num = n;
            switch (l[0].toLatin1()) {
            case 'r': *type = D8R_TEMP; return true;
            case 'v': *type = D8R_INPUT; return true;
            case 'c': *type = D8R_CONST; return true;
            case 't': if (ps) { *type = D8R_ADDR; return true; } break;   /* (ps: D3DSPR_TEXTURE, the same 3) */
            }
        }
        return fail("bad register " + r);
    }
    static int comp(QChar c)
    {
        switch (c.toLower().toLatin1()) { case 'x': case 'r': return 0; case 'y': case 'g': return 1; case 'z': case 'b': return 2; case 'w': case 'a': return 3; }
        return -1;
    }
    bool dest(QString s, vb_u32 *tok, int sat, int shift)
    {
        int mask = 0xF;
        int dot = s.lastIndexOf('.');
        if (dot > 0 && !s.mid(dot + 1).contains(']')) {
            mask = 0;
            for (QChar c : s.mid(dot + 1)) { int k = comp(c); if (k < 0) return fail("bad write mask " + s); mask |= 1 << k; }
            s = s.left(dot);
        }
        int type, num; bool rel;
        if (!reg(s, &type, &num, &rel)) return false;
        *tok = 0x80000000u | ((vb_u32)type << 28) | (vb_u32)num | ((vb_u32)mask << 16) | ((vb_u32)sat << 20) | ((vb_u32)(shift & 0xF) << 24);
        return true;
    }
    bool src(QString s, vb_u32 *tok)
    {
        s = s.trimmed();
        int mod = 0;
        bool neg = false, compl1 = false;
        if (s.startsWith('-')) { neg = true; s = s.mid(1).trimmed(); }
        if (s.startsWith("1-")) { compl1 = true; s = s.mid(2).trimmed(); }
        QString sw;
        int dot = s.lastIndexOf('.');
        if (dot > 0 && !s.mid(dot + 1).contains(']') && !s.mid(dot + 1).contains('_')) { sw = s.mid(dot + 1); s = s.left(dot); }
        QString l = s.toLower();
        bool bias = false, bx2 = false, x2 = false;
        for (;;) {                               /* the modifiers of ps: r0_bias, t0_bx2, r1_x2 */
            if (l.endsWith("_bias")) { bias = true; l.chop(5); }
            else if (l.endsWith("_bx2")) { bx2 = true; l.chop(4); }
            else if (l.endsWith("_x2")) { x2 = true; l.chop(3); }
            else if (l.endsWith("_dz") || l.endsWith("_db") || l.endsWith("_dw") || l.endsWith("_da")) l.chop(3);
            else break;
        }
        if (sw.isEmpty()) {                      /* (a swizzle after the modifier: t0_bx2.a) */
            int d2 = l.lastIndexOf('.');
            if (d2 > 0 && !l.mid(d2 + 1).contains(']')) { sw = l.mid(d2 + 1); l = l.left(d2); }
        }
        if (compl1) mod = 6;
        else if (bx2) mod = neg ? 5 : 4;
        else if (bias) mod = neg ? 3 : 2;
        else if (x2) mod = neg ? 8 : 7;
        else if (neg) mod = 1;
        int type, num; bool rel;
        if (!reg(l, &type, &num, &rel)) return false;
        vb_u32 swz = 0xE4;                       /* .xyzw */
        if (!sw.isEmpty()) {
            int c[4];
            for (int i = 0; i < 4; i++) {
                int k = comp(i < sw.size() ? sw[i] : sw[sw.size() - 1]);
                if (k < 0) return fail("bad swizzle " + sw);
                c[i] = k;
            }
            swz = (vb_u32)(c[0] | c[1] << 2 | c[2] << 4 | c[3] << 6);
        }
        *tok = 0x80000000u | ((vb_u32)type << 28) | (vb_u32)num | (swz << 16) | ((vb_u32)mod << 24) | (rel ? 1u << 13 : 0);
        return true;
    }
};
/* the words of the source: names and operands, ',' apart; c[a0.x + 1] one word; comments (; //) out */
static QStringList d8_asm_words(const QString &src, std::vector<int> *lines)
{
    QStringList w;
    QString cur;
    int line = 1, depth = 0;
    auto flush = [&]() { if (!cur.isEmpty()) { w << cur; lines->push_back(line); cur.clear(); } };
    for (int i = 0; i < src.size(); i++) {
        QChar c = src[i];
        if (c == ';' || (c == '/' && i + 1 < src.size() && src[i + 1] == '/')) {
            while (i < src.size() && src[i] != '\n') i++;
            flush(); line++;
            continue;
        }
        if (c == '[') depth++;
        if (c == ']') depth--;
        if (depth > 0) { if (!c.isSpace()) cur += c; continue; }
        if (c == '\n') { flush(); line++; continue; }
        if (c.isSpace()) { flush(); continue; }
        if (c == ',') { flush(); w << ","; lines->push_back(line); continue; }
        cur += c;
    }
    flush();
    return w;
}
/* what D3DX refuses as it assembles (rd34): a component of a temporary register read before it is written (ps: a
   texture register before tex / texcoord) */
static bool d8_validate(const std::vector<vb_u32> &T, QString *err)
{
    bool ps = (T[0] & 0xFFFF0000u) == 0xFFFF0000u;
    int wr[16] = {}, tw[8] = {};                 /* the components written of r0.., of t0.. */
    size_t i = 1;
    int n = 0;
    while (i < T.size()) {
        vb_u32 ins = T[i++];
        int op = (int)(ins & 0xFFFF);
        if (op == 0xFFFF) break;
        n++;
        const D8OpInfo *oi = d8_op_by_code(op);
        if (!oi) break;
        if (op == 81) { i += 5; continue; }
        vb_u32 dt = oi->dest ? T[i++] : 0;
        int mask = (int)((dt >> 16) & 0xF);
        for (int k = 0; k < oi->nsrc && i < T.size(); k++) {
            vb_u32 st = T[i++];
            int type = (int)((st >> 28) & 7), num = (int)(st & 0x7FF);
            vb_u32 swz = (st >> 16) & 0xFF;
            int need = 0;
            auto use = [&](int c) { need |= 1 << ((swz >> (2 * c)) & 3); };
            switch (op) {
            case 8: case 23: case 22: case 24: for (int c = 0; c < 3; c++) use(c); break;   /* dp3, m3x* */
            case 9: case 20: case 21: for (int c = 0; c < 4; c++) use(c); break;
            case 6: case 7: case 14: case 15: case 78: case 79: use(3); break;              /* the scalar ones: .w */
            case 16: use(0); use(1); use(3); break;
            case 17: if (k == 0) { use(1); use(2); } else { use(1); use(3); } break;
            default: for (int c = 0; c < 4; c++) if (mask & (1 << c)) use(c);
            }
            int rows = op == 20 || op == 22 ? 4 : op == 21 || op == 23 ? 3 : op == 24 ? 2 : 1;
            for (int r = 0; r < (k == 1 ? rows : 1); r++) {
                int nn = num + r;
                if (type == D8R_TEMP && nn < 16 && (need & ~wr[nn])) {
                    *err = QString("(%1): error: read of an uninitialized component of r%2").arg(n).arg(nn);
                    return false;
                }
                if (ps && type == D8R_ADDR && nn < 8 && !tw[nn]) {
                    *err = QString("(%1): error: read of the texture register t%2 before it is loaded").arg(n).arg(nn);
                    return false;
                }
            }
        }
        if (!oi->dest) continue;
        int type = (int)((dt >> 28) & 7), num = (int)(dt & 0x7FF);
        int wm = op >= 20 && op <= 24 ? mask : mask;
        if (type == D8R_TEMP && num < 16) wr[num] |= wm;
        if (ps && type == D8R_ADDR && num < 8) tw[num] = 1;
    }
    return true;
}
/* D3DXAssembleShader: the tokens of the source; false and the message of the error */
static bool d8_assemble(const QString &src, std::vector<vb_u32> *out, QString *err, std::vector<vb_u32> *consts = nullptr,
                        bool *checked = nullptr)
{
    D8Asm A;
    std::vector<int> lines;
    QStringList w = d8_asm_words(src, &lines);
    int i = 0;
    auto at = [&](int k) { A.line = k < (int)lines.size() ? lines[(size_t)k] : A.line; };
    if (w.isEmpty()) { *err = "(1): error: no shader"; return false; }
    {
        at(0);
        QString v = w[0].toLower();
        QRegularExpressionMatch m = QRegularExpression("^(vs|ps)\\.(\\d)\\.(\\d)$").match(v);
        if (!m.hasMatch()) { *err = A.err.isEmpty() ? "(1): error: the version (vs.1.1, ps.1.1) first" : A.err; return false; }
        A.ps = m.captured(1) == "ps";
        A.out.push_back((A.ps ? 0xFFFF0000u : 0xFFFE0000u) | (vb_u32)(m.captured(2).toInt() << 8) | (vb_u32)m.captured(3).toInt());
        i = 1;
    }
    while (i < w.size()) {
        at(i);
        QString name = w[i++].toLower();
        bool coissue = false;
        if (name.startsWith('+')) { coissue = true; name = name.mid(1); if (name.isEmpty() && i < w.size()) name = w[i++].toLower(); }
        int sat = 0, shift = 0;
        QStringList parts = name.split('_');
        QString base = parts[0];
        for (int k = 1; k < parts.size(); k++) {
            if (parts[k] == "sat") sat = 1;
            else if (parts[k] == "x2") shift = 1;
            else if (parts[k] == "x4") shift = 2;
            else if (parts[k] == "x8") shift = 3;
            else if (parts[k] == "d2") shift = 0xF;
            else if (parts[k] == "d4") shift = 0xE;
            else if (parts[k] == "d8") shift = 0xD;
            else { A.fail("unknown modifier " + parts[k]); break; }
        }
        if (!A.err.isEmpty()) break;
        const D8OpInfo *op = d8_op_by_name(base);
        if (!op) { A.fail("unknown instruction " + base); break; }
        auto operand = [&](QString *o) -> bool {
            if (i >= w.size() || w[i] == ",") return A.fail("an operand missing after " + base);
            *o = w[i++];
            /* (an operand of more words: "- c7.x", "1 - t0") */
            while (i < w.size() && w[i] != "," && (*o == "-" || o->endsWith('-') || (*o == "1" && w[i].startsWith('-')))) *o += w[i++];
            return true;
        };
        auto comma = [&]() -> bool { if (i < w.size() && w[i] == ",") { i++; return true; } return A.fail("',' expected after " + base); };
        A.out.push_back((vb_u32)op->op | (coissue ? 0x40000000u : 0));
        if (op->op == 81) {                      /* def c0, x, y, z, w */
            QString d; vb_u32 t;
            if (!operand(&d) || !A.dest(d, &t, 0, 0)) break;
            A.out.push_back(t);
            for (int k = 0; k < 4; k++) {
                QString f;
                if (!comma() || !operand(&f)) break;
                bool ok; float x = f.toFloat(&ok);
                if (!ok) { A.fail("bad number " + f); break; }
                vb_u32 b; memcpy(&b, &x, 4); A.out.push_back(b);
            }
            if (!A.err.isEmpty()) break;
            continue;
        }
        if (op->dest) {
            QString d; vb_u32 t;
            if (!operand(&d) || !A.dest(d, &t, sat, shift)) break;
            A.out.push_back(t);
        }
        for (int k = 0; k < op->nsrc; k++) {
            QString s; vb_u32 t;
            if (!comma() || !operand(&s) || !A.src(s, &t)) break;
            A.out.push_back(t);
        }
        if (!A.err.isEmpty()) break;
    }
    if (!A.err.isEmpty()) { *err = A.err; return false; }
    A.out.push_back(0x0000FFFFu);
    if (checked) *checked = true;              /* (assembled: what fails now is the check of D3DX) */
    if (!d8_validate(A.out, err)) return false;
    if (!A.ps) {                                 /* vs: the def ones go out, as D3DVSD_CONST tokens (the Constants) */
        std::vector<vb_u32> t;
        for (size_t i = 0; i < A.out.size();) {
            vb_u32 x = A.out[i];
            if (i > 0 && (x & 0x8000FFFFu) == 81) {
                if (consts) {
                    consts->push_back(0x80000000u | (1u << 25) | (A.out[i + 1] & 0x7F));
                    for (int k = 0; k < 4; k++) consts->push_back(A.out[i + 2 + (size_t)k]);
                }
                i += 6;
                continue;
            }
            t.push_back(x);
            i++;
            if (i > 1 && (x & 0x80000000u) == 0) {   /* (an instruction: its parameters as they are) */
                while (i < A.out.size() && (A.out[i] & 0x80000000u)) t.push_back(A.out[i++]);
            }
        }
        A.out = t;
    }
    /* (the comment D3DX puts after the version: "D3DX8 Shader Assembler Version 0.91", rd34) */
    static const char who[36] = "D3DX8 Shader Assembler Version 0.91";
    std::vector<vb_u32> c(10);
    c[0] = 0x0009FFFEu;
    memcpy(&c[1], who, 36);
    A.out.insert(A.out.begin() + 1, c.begin(), c.end());
    *out = A.out;
    return true;
}

/* ---------------------------------------------------------------- the declarations of the vertices */
struct D8DeclReg { int stream, reg, type, offset; };
struct D8Decl {
    std::vector<D8DeclReg> regs;
    std::vector<std::pair<int, std::array<float, 4>>> consts;   /* D3DVSD_CONST */
    vb_i32 fvf = 0;                              /* (the fixed function: the FVF the registers come to) */
};
static int d8_decl_size(int type)
{
    switch (type) { case 0: return 4; case 1: return 8; case 2: return 12; case 3: return 16; case 4: return 4; case 5: return 4; case 6: return 4; case 7: return 8; }
    return 0;
}
static void d8_decl_parse(const vb_i32 *decl, D8Decl *D)
{
    int stream = 0, off[16] = {};
    int tex = 0;
    for (int i = 0; decl && i < 1024; i++) {
        vb_u32 t = (vb_u32)decl[i];
        if (t == 0xFFFFFFFFu) break;
        switch (t >> 29) {
        case 1: stream = (int)(t & 0xF); break;  /* D3DVSD_STREAM */
        case 2:
            if (t & (1u << 28)) off[stream] += 4 * (int)((t >> 16) & 0xF);   /* D3DVSD_SKIP */
            else {
                int reg = (int)(t & 0x1F), type = (int)((t >> 16) & 0xF);
                D->regs.push_back({ stream, reg, type, off[stream] });
                off[stream] += d8_decl_size(type);
                if (reg == 0) D->fvf |= 2; else if (reg == 3) D->fvf |= 0x10; else if (reg == 5) D->fvf |= 0x40;
                else if (reg == 6) D->fvf |= 0x80; else if (reg >= 7 && reg <= 14) tex = std::max(tex, reg - 6);
            }
            break;
        case 4: {                                /* D3DVSD_CONST(addr, count), count x 4 floats */
            int addr = (int)(t & 0x7F), cnt = (int)((t >> 25) & 0xF);
            for (int k = 0; k < cnt; k++) {
                std::array<float, 4> v;
                for (int j = 0; j < 4; j++) memcpy(&v[(size_t)j], &decl[i + 1 + 4 * k + j], 4);
                D->consts.push_back({ addr + k, v });
            }
            i += 4 * cnt;
            break;
        }
        }
    }
    D->fvf |= tex << 8;
}
/* a register of a vertex: the floats of its type (the others 0, w 1) */
static void d8_decl_read(const vb_u8 *p, int type, float v[4])
{
    v[0] = v[1] = v[2] = 0; v[3] = 1;
    switch (type) {
    case 0: case 1: case 2: case 3: memcpy(v, p, (size_t)(type + 1) * 4); break;
    case 4: { vb_u32 c; memcpy(&c, p, 4); v[0] = ((c >> 16) & 255) / 255.0f; v[1] = ((c >> 8) & 255) / 255.0f; v[2] = (c & 255) / 255.0f; v[3] = ((c >> 24) & 255) / 255.0f; break; }
    case 5: for (int k = 0; k < 4; k++) v[k] = p[k]; break;
    case 6: { vb_i16 s[2]; memcpy(s, p, 4); v[0] = s[0]; v[1] = s[1]; break; }
    case 7: { vb_i16 s[4]; memcpy(s, p, 8); for (int k = 0; k < 4; k++) v[k] = s[k]; break; }
    }
}

/* ---------------------------------------------------------------- the machine */
struct D8Shader {
    bool ps = false;
    int ver = 0;                                 /* major << 8 | minor */
    std::vector<vb_u32> tok;
    D8Decl decl;
    bool func = false;                           /* a vertex shader with a function (else the declaration only) */
    std::vector<std::pair<int, std::array<float, 4>>> defs;   /* def */
};
struct D8VS {
    float v[16][4], r[12][4], a0 = 0;
    const float (*c)[4];
    float pos[4], fog, pts, d[2][4], t[8][4];
};
static inline float d8_sw(const float *s, vb_u32 swz, int i) { return s[(swz >> (2 * i)) & 3]; }
/* a source: the register, the swizzle, the modifier */
static void d8_src(vb_u32 tok, const float *reg, float out[4])
{
    vb_u32 swz = (tok >> 16) & 0xFF;
    int mod = (int)((tok >> 24) & 0xF);
    for (int i = 0; i < 4; i++) {
        float x = d8_sw(reg, swz, i);
        switch (mod) {
        case 1: x = -x; break;
        case 2: x = x - 0.5f; break;
        case 3: x = -(x - 0.5f); break;
        case 4: x = 2 * (x - 0.5f); break;
        case 5: x = -2 * (x - 0.5f); break;
        case 6: x = 1 - x; break;
        case 7: x = 2 * x; break;
        case 8: x = -2 * x; break;
        }
        out[i] = x;
    }
}
static void d8_write(vb_u32 tok, float *reg, const float val[4], bool ps)
{
    int mask = (int)((tok >> 16) & 0xF);
    int shift = (int)((tok >> 24) & 0xF);
    float sc = shift == 1 ? 2 : shift == 2 ? 4 : shift == 3 ? 8 : shift == 0xF ? 0.5f : shift == 0xE ? 0.25f : shift == 0xD ? 0.125f : 1;
    bool sat = (tok >> 20) & 1;
    for (int i = 0; i < 4; i++) {
        if (!(mask & (1 << i))) continue;
        float x = val[i] * sc;
        if (sat) x = x < 0 ? 0 : x > 1 ? 1 : x;
        else if (ps) x = x < -1 ? -1 : x > 1 ? 1 : x;    /* (the range of ps.1.x: MaxPixelShaderValue 1) */
        reg[i] = x;
    }
}
static float d8_dp(const float *a, const float *b, int n) { float s = 0; for (int i = 0; i < n; i++) s += a[i] * b[i]; return s; }
/* the arithmetic both kinds of shaders have: d the result of op on the sources s */
static bool d8_alu(int op, const float s[3][4], float d[4], const float *msrc1row[4])
{
    switch (op) {
    case 1: for (int i = 0; i < 4; i++) d[i] = s[0][i]; return true;
    case 2: for (int i = 0; i < 4; i++) d[i] = s[0][i] + s[1][i]; return true;
    case 3: for (int i = 0; i < 4; i++) d[i] = s[0][i] - s[1][i]; return true;
    case 4: for (int i = 0; i < 4; i++) d[i] = s[0][i] * s[1][i] + s[2][i]; return true;
    case 5: for (int i = 0; i < 4; i++) d[i] = s[0][i] * s[1][i]; return true;
    case 6: { float x = s[0][3]; float r = x == 1 ? 1 : x == 0 ? INFINITY : 1 / x; for (int i = 0; i < 4; i++) d[i] = r; return true; }
    case 7: { float x = std::fabs(s[0][3]); float r = x == 1 ? 1 : x == 0 ? INFINITY : 1 / std::sqrt(x); for (int i = 0; i < 4; i++) d[i] = r; return true; }
    case 8: { float r = d8_dp(s[0], s[1], 3); for (int i = 0; i < 4; i++) d[i] = r; return true; }
    case 9: { float r = d8_dp(s[0], s[1], 4); for (int i = 0; i < 4; i++) d[i] = r; return true; }
    case 10: for (int i = 0; i < 4; i++) d[i] = std::min(s[0][i], s[1][i]); return true;
    case 11: for (int i = 0; i < 4; i++) d[i] = std::max(s[0][i], s[1][i]); return true;
    case 12: for (int i = 0; i < 4; i++) d[i] = s[0][i] < s[1][i] ? 1.0f : 0.0f; return true;
    case 13: for (int i = 0; i < 4; i++) d[i] = s[0][i] >= s[1][i] ? 1.0f : 0.0f; return true;
    case 14: { float r = std::exp2(s[0][3]); for (int i = 0; i < 4; i++) d[i] = r; return true; }
    case 15: { float x = std::fabs(s[0][3]); float r = x == 0 ? -INFINITY : std::log2(x); for (int i = 0; i < 4; i++) d[i] = r; return true; }
    case 16: {                                   /* lit: (1, N.L, (N.H)^power, 1) */
        float nl = s[0][0], nh = s[0][1], pw = std::max(-127.9961f, std::min(127.9961f, s[0][3]));
        d[0] = 1; d[1] = std::max(nl, 0.0f); d[2] = nl > 0 && nh > 0 ? std::pow(nh, pw) : 0; d[3] = 1;
        return true;
    }
    case 17: d[0] = 1; d[1] = s[0][1] * s[1][1]; d[2] = s[0][2]; d[3] = s[1][3]; return true;
    case 18: for (int i = 0; i < 4; i++) d[i] = s[0][i] * s[1][i] + (1 - s[0][i]) * s[2][i]; return true;
    case 19: for (int i = 0; i < 4; i++) d[i] = s[0][i] - std::floor(s[0][i]); return true;
    case 20: case 21: case 22: case 23: case 24: {  /* m4x4 ... m3x2: the rows are the registers after the second source */
        int cols = op == 20 || op == 21 ? 4 : 3, rows = op == 20 || op == 22 ? 4 : op == 24 ? 2 : 3;
        for (int i = 0; i < 4; i++) d[i] = 0;
        for (int r = 0; r < rows; r++) d[r] = msrc1row[r] ? d8_dp(s[0], msrc1row[r], cols) : 0;
        return true;
    }
    case 78: {                                   /* expp */
        float w = s[0][3], f = std::floor(w);
        d[0] = std::exp2(f); d[1] = w - f; d[2] = std::exp2(w); d[3] = 1;
        return true;
    }
    case 79: {                                   /* logp */
        float x = std::fabs(s[0][3]);
        if (x == 0) { d[0] = d[1] = d[2] = -INFINITY; d[3] = 1; return true; }
        int e; float m = std::frexp(x, &e);
        d[0] = (float)(e - 1); d[1] = m * 2; d[2] = std::log2(x); d[3] = 1;
        return true;
    }
    case 80: for (int i = 0; i < 4; i++) d[i] = s[0][i] > 0.5f ? s[1][i] : s[2][i]; return true;   /* cnd */
    case 88: for (int i = 0; i < 4; i++) d[i] = s[0][i] >= 0 ? s[1][i] : s[2][i]; return true;   /* cmp */
    }
    return false;
}
/* a vertex shader on one vertex (the inputs in m->v, the constants in m->c) */
static void d8_run_vs(const D8Shader *S, D8VS *m)
{
    static const float zero[4] = { 0, 0, 0, 0 };
    float other[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 4; i++) { m->pos[i] = 0; m->d[0][i] = 0; m->d[1][i] = 0; }
    m->d[0][3] = m->d[1][3] = 0;
    for (auto &t : m->t) for (int i = 0; i < 4; i++) t[i] = 0;
    m->fog = 1; m->pts = 1;
    for (auto &r : m->r) for (int i = 0; i < 4; i++) r[i] = 0;
    auto regp = [&](vb_u32 tok, bool dst) -> float * {
        int type = (int)((tok >> 28) & 7), n = (int)(tok & 0x7FF);
        switch (type) {
        case D8R_TEMP: return n < 12 ? m->r[n] : other;
        case D8R_INPUT: return n < 16 ? m->v[n] : other;
        case D8R_CONST: {
            if (dst) return other;
            if (tok & (1u << 13)) n += (int)std::floor(m->a0);
            return n >= 0 && n < 96 ? (float *)m->c[n] : (float *)zero;
        }
        case D8R_ADDR: return other;
        case D8R_RASTOUT: if (n == 0) return m->pos; return other;
        case D8R_ATTROUT: return n < 2 ? m->d[n] : other;
        case D8R_TEXOUT: return n < 8 ? m->t[n] : other;
        }
        return other;
    };
    const std::vector<vb_u32> &T = S->tok;
    size_t i = 1;
    while (i < T.size()) {
        vb_u32 ins = T[i++];
        int op = (int)(ins & 0xFFFF);
        if (op == 0xFFFF) break;
        if (op == 0xFFFE) { i += (ins >> 16) & 0x7FFF; continue; }   /* a comment */
        const D8OpInfo *oi = d8_op_by_code(op);
        if (!oi) break;
        if (op == 81) { i += 5; continue; }
        vb_u32 dt = oi->dest ? T[i++] : 0;
        float s[3][4] = {};
        const float *rows[4] = {};
        for (int k = 0; k < oi->nsrc && i < T.size(); k++) {
            vb_u32 st = T[i++];
            d8_src(st, regp(st, false), s[k]);
            if (k == 1 && op >= 20 && op <= 24) {
                for (int r = 0; r < 4; r++) {
                    vb_u32 rt = (st & ~0x7FFu) | ((st & 0x7FF) + (vb_u32)r);
                    rows[r] = regp(rt, false);
                }
            }
        }
        float d[4];
        if (!d8_alu(op, s, d, rows)) continue;
        if (!oi->dest) continue;
        int type = (int)((dt >> 28) & 7), n = (int)(dt & 0x7FF);
        if (type == D8R_ADDR) { if (dt & (1u << 16)) m->a0 = std::floor(d[0]); continue; }
        if (type == D8R_RASTOUT && n == 1) { if (dt & (0xFu << 16)) m->fog = d[0]; continue; }   /* oFog.x */
        if (type == D8R_RASTOUT && n == 2) { m->pts = d[0]; continue; }
        d8_write(dt, regp(dt, true), d, false);
    }
}
/* a pixel shader: the inputs of the pixel (0..255 as the rasterizer has them), its color */
struct D8PSCtx { const D8Shader *S; const float (*c)[4]; };
static void d8_run_ps(const void *ctx, ImDraw *D, const float diff[4], const float spec[3], const float tc[8][2], float out[4], bool *kill)
{
    const D8PSCtx *X = (const D8PSCtx *)ctx;
    const D8Shader *S = X->S;
    ImDev *d = D->d;
    float v[2][4] = { { diff[0] / 255, diff[1] / 255, diff[2] / 255, diff[3] / 255 }, { spec[0] / 255, spec[1] / 255, spec[2] / 255, 1 } };
    float r[2][4] = {}, t[4][4] = {}, other[4] = {};
    float c[8][4];
    for (int k = 0; k < 8; k++) for (int j = 0; j < 4; j++) c[k][j] = X->c[k][j];
    for (const auto &df : S->defs) if (df.first >= 0 && df.first < 8) for (int j = 0; j < 4; j++) c[df.first][j] = df.second[(size_t)j];
    auto sample = [&](int st, float u, float vv, float o[4]) {
        if (st < 0 || st > 7 || !D->has[st]) { o[0] = o[1] = o[2] = 0; o[3] = 1; return; }
        bool key;
        vb_u32 px = im_texel(&D->tex[st], u, vv, d->tss[st][13], d->tss[st][14], d->tss[st][16] == 2, &key);
        o[0] = ((px >> 16) & 255) / 255.0f; o[1] = ((px >> 8) & 255) / 255.0f; o[2] = (px & 255) / 255.0f; o[3] = ((px >> 24) & 255) / 255.0f;
    };
    auto regp = [&](vb_u32 tok) -> float * {
        int type = (int)((tok >> 28) & 7), n = (int)(tok & 0x7FF);
        switch (type) {
        case D8R_TEMP: return n < 2 ? r[n] : other;
        case D8R_INPUT: return n < 2 ? v[n] : other;
        case D8R_CONST: return n < 8 ? c[n] : other;
        case D8R_ADDR: return n < 4 ? t[n] : other;
        }
        return other;
    };
    const std::vector<vb_u32> &T = S->tok;
    size_t i = 1;
    while (i < T.size()) {
        vb_u32 ins = T[i++];
        int op = (int)(ins & 0xFFFF);
        if (op == 0xFFFF) break;
        if (op == 0xFFFE) { i += (ins >> 16) & 0x7FFF; continue; }
        const D8OpInfo *oi = d8_op_by_code(op);
        if (!oi) break;
        if (op == 81) { i += 5; continue; }
        vb_u32 dt = oi->dest ? T[i++] : 0;
        int dn = (int)(dt & 0x7FF);
        float s[3][4] = {};
        vb_u32 st0 = 0;
        for (int k = 0; k < oi->nsrc && i < T.size(); k++) { vb_u32 st = T[i++]; if (!k) st0 = st; d8_src(st, regp(st), s[k]); }
        float res[4];
        switch (op) {
        case 66: if (dn < 4) sample(dn, tc[dn][0], tc[dn][1], t[dn]); continue;   /* tex */
        case 64: if (dn < 4) { t[dn][0] = std::max(0.0f, std::min(1.0f, tc[dn][0])); t[dn][1] = std::max(0.0f, std::min(1.0f, tc[dn][1])); t[dn][2] = 0; t[dn][3] = 1; } continue;
        case 65: if (dn < 4 && (tc[dn][0] < 0 || tc[dn][1] < 0)) { *kill = true; return; } continue;   /* texkill */
        case 67: case 68: {                      /* texbem(l): the coordinates moved by the bump map (the matrix of the stage) */
            if (dn >= 4) continue;
            int sn = (int)(st0 & 0x7FF);
            float du = sn < 4 ? t[sn][0] : 0, dv = sn < 4 ? t[sn][1] : 0;
            auto f = [&](int k) { float x; memcpy(&x, &d->tss[dn][k], 4); return x; };
            float u = tc[dn][0] + f(7) * du + f(9) * dv, vv = tc[dn][1] + f(8) * du + f(10) * dv;
            sample(dn, u, vv, t[dn]);
            if (op == 68) { float l = t[sn][2] * f(22) + f(23); for (int j = 0; j < 3; j++) t[dn][j] = std::min(1.0f, t[dn][j] * l); }
            continue;
        }
        case 69: if (dn < 4) sample(dn, s[0][3], s[0][0], t[dn]); continue;   /* texreg2ar */
        case 70: if (dn < 4) sample(dn, s[0][1], s[0][2], t[dn]); continue;   /* texreg2gb */
        case 82: if (dn < 4) sample(dn, s[0][0], s[0][1], t[dn]); continue;   /* texreg2rgb */
        case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 83: case 84: case 85: case 86: case 87:
            if (dn < 4) sample(dn, tc[dn][0], tc[dn][1], t[dn]);   /* (the 3x3 ones: the 2D coordinates only) */
            continue;
        }
        if (!d8_alu(op, s, res, nullptr)) continue;
        if (oi->dest) d8_write(dt, regp(dt), res, true);
    }
    for (int k = 0; k < 4; k++) out[k] = std::max(0.0f, std::min(1.0f, r[0][k])) * 255.0f;
}
/* the tokens of CreateVertexShader / CreatePixelShader: up to D3DSIO_END (the version first) */
static bool d8_shader_of(const vb_i32 *f, bool ps, D8Shader *S)
{
    if (!f) return false;
    vb_u32 v = (vb_u32)f[0];
    if ((v & 0xFFFF0000u) != (ps ? 0xFFFF0000u : 0xFFFE0000u)) return false;
    S->ps = ps; S->ver = (int)(v & 0xFFFF);
    S->tok.push_back(v);
    int i = 1;
    while (i < 65536) {                          /* an instruction, then its parameters (bit 31) */
        vb_u32 t = (vb_u32)f[i++];
        S->tok.push_back(t);
        int op = (int)(t & 0xFFFF);
        if (op == 0xFFFF) break;
        if (op == 0xFFFE) { int n = (int)((t >> 16) & 0x7FFF); for (int k = 0; k < n; k++) S->tok.push_back((vb_u32)f[i++]); continue; }
        if (op == 81) {                          /* def: the register, 4 floats */
            std::array<float, 4> c;
            for (int k = 0; k < 4; k++) memcpy(&c[(size_t)k], &f[i + 1 + k], 4);
            S->defs.push_back({ (int)(f[i] & 0x7FF), c });
            for (int k = 0; k < 5; k++) S->tok.push_back((vb_u32)f[i++]);
            continue;
        }
        while (i < 65536 && ((vb_u32)f[i] & 0x80000000u)) S->tok.push_back((vb_u32)f[i++]);
    }
    return S->tok.size() > 1 && S->tok.back() == 0x0000FFFFu;
}
