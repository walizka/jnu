/* JNU Script: the tiny language JNU apps are written in.
 *
 *   # comment                      label:
 *   print Hello $name              printn no newline
 *   set name some text             let x = (x + 1) * 2
 *   input name What is your name?  key k            (one key press)
 *   if $x > 10 then print big      if $a == yes goto done
 *   goto label   gosub label   return   end
 *   rand x 1 100   len n $text   sleep 500   cls   color 2   color
 *   run ls                         (any shell command)
 *   at row col   cursor off|on     inkey k (no waiting: empty if no key)
 *   chr c 65     ord n A     mid part 2 3 text     find pos needle text
 *   keys: letters, enter, space, up, down, left, right, esc, btnA, btnB
 *   $cols and $rows hold the screen size
 *   http w https://wttr.in/?format=3   (download into a variable, text only)
 *
 * $var is replaced by its value everywhere. In 'let', bare names are variables.
 * $args holds what was typed after the app name. Ctrl+C stops a script. */
#include "yadwos.h"

#define MAX_LINES 256
#ifndef NVARS
#define NVARS     128   /* the PC build raises this: wide screens need one per column in cmatrix */
#endif
#define VNAME     12
#define VVAL      96
#define LINE      200

static struct { char name[VNAME]; char val[VVAL]; } vars[NVARS];
static int nvars;
static const char *lines[MAX_LINES];
static int nlines, pc, stop;
static int stack[8], sp;
static uint32_t rng = 2463534242u;

static void err(const char *msg) {
    kprintf("\033[1;31mscript error\033[0m (line %d): %s\n", pc + 1, msg);
    stop = 1;
}

/* ---------- variables ---------- */
static const char *var_get(const char *name) {
    for (int i = 0; i < nvars; i++) if (kstreq(vars[i].name, name)) return vars[i].val;
    return "";
}
static void var_set(const char *name, const char *val) {
    int i;
    for (i = 0; i < nvars; i++) if (kstreq(vars[i].name, name)) break;
    if (i == nvars) { if (nvars == NVARS) { err("too many variables"); return; } nvars++; }
    kstrlcpy(vars[i].name, name, VNAME);
    kstrlcpy(vars[i].val, val, VVAL);
}
static void var_set_int(const char *name, int v) {
    char buf[12]; int i = 11, neg = v < 0;
    unsigned u = neg ? -(unsigned)v : (unsigned)v;
    buf[i] = 0;
    do { buf[--i] = '0' + u % 10; u /= 10; } while (u);
    if (neg) buf[--i] = '-';
    var_set(name, buf + i);
}

static int is_id(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

/* $name -> value */
static void interpolate(const char *in, char *out, size_t max) {
    size_t n = 0;
    while (*in && n + 1 < max) {
        if (*in == '$' && is_id(in[1])) {
            char name[VNAME]; int k = 0;
            in++;
            while (is_id(*in)) { if (k < VNAME - 1) name[k++] = *in; in++; }
            name[k] = 0;
            for (const char *v = var_get(name); *v && n + 1 < max; v++) out[n++] = *v;
        } else out[n++] = *in++;
    }
    out[n] = 0;
}

/* ---------- integer expressions ---------- */
static const char *ep;
static int eerr;
static void skip(void) { while (*ep == ' ') ep++; }
static int expr(void);
static int atom(void) {
    skip();
    if (*ep == '(') { ep++; int v = expr(); skip(); if (*ep == ')') ep++; else eerr = 1; return v; }
    if (*ep == '-') { ep++; return -atom(); }
    if (*ep >= '0' && *ep <= '9') { int v = 0; while (*ep >= '0' && *ep <= '9') v = v * 10 + (*ep++ - '0'); return v; }
    if (is_id(*ep)) {
        char name[VNAME]; int k = 0;
        while (is_id(*ep)) { if (k < VNAME - 1) name[k++] = *ep; ep++; }
        name[k] = 0;
        const char *val = var_get(name);
        if (!*val) return 0;                     /* unset (or empty) counts as 0 */
        int ok, v = katoi(val, &ok);
        if (!ok) eerr = 1;
        return v;
    }
    eerr = 1;
    return 0;
}
static int term(void) {
    int v = atom();
    for (;;) {
        skip();
        char op = *ep;
        if (op != '*' && op != '/' && op != '%') return v;
        ep++;
        int r = atom();
        if (op == '*') v *= r;
        else if (r == 0) { eerr = 2; return 0; }
        else v = (op == '/') ? v / r : v % r;
    }
}
static int expr(void) {
    int v = term();
    for (;;) {
        skip();
        if (*ep == '+') { ep++; v += term(); }
        else if (*ep == '-') { ep++; v -= term(); }
        else return v;
    }
}
static int eval(const char *s, int *ok) {
    ep = s; eerr = 0;
    int v = expr();
    skip();
    if (*ep) eerr = 1;
    *ok = !eerr;
    return v;
}

/* ---------- helpers ---------- */
static char *word(char **s) {                /* cut the next space-separated word */
    while (**s == ' ') (*s)++;
    char *w = *s;
    while (**s && **s != ' ') (*s)++;
    if (**s) *(*s)++ = 0;
    while (**s == ' ') (*s)++;
    return w;
}
static char *word1(char **s) {               /* like word(), but keeps the rest's leading spaces */
    while (**s == ' ') (*s)++;
    char *w = *s;
    while (**s && **s != ' ') (*s)++;
    if (**s) *(*s)++ = 0;
    return w;
}
static char *find_str(char *s, const char *pat) {
    size_t n = kstrlen(pat);
    for (; *s; s++) { size_t i = 0; while (i < n && s[i] == pat[i]) i++; if (i == n) return s; }
    return 0;
}
static void trim(char *s) {
    size_t n = kstrlen(s);
    while (n && s[n - 1] == ' ') s[--n] = 0;
}
static int find_label(const char *name) {
    size_t n = kstrlen(name);
    for (int i = 0; i < nlines; i++) {
        const char *l = lines[i];
        while (*l == ' ') l++;
        size_t k = 0;
        while (k < n && l[k] == name[k]) k++;
        if (k == n && l[k] == ':') return i;
    }
    return -1;
}
static void jump(const char *label) {
    int t = find_label(label);
    if (t < 0) { err("no such label"); return; }
    pc = t;   /* the label line is a no-op; pc++ follows */
}

/* "a OP b" -> true/false. Numbers compare as numbers, anything else as text. */
static int condition(char *c) {
    static const char *ops[] = {"==", "!=", "<=", ">=", "<", ">"};
    for (int k = 0; k < 6; k++) {
        char *o = find_str(c, ops[k]);
        if (!o) continue;
        size_t ol = kstrlen(ops[k]);
        char left[LINE]; size_t ln = o - c;
        if (ln >= LINE) ln = LINE - 1;
        kmemmove(left, c, ln); left[ln] = 0;
        char *right = o + ol;
        trim(left);
        char *l = left; while (*l == ' ') l++;
        while (*right == ' ') right++;
        trim(right);
        int okl, okr, a = eval(l, &okl), b = eval(right, &okr);
        if (okl && okr) {
            switch (k) {
            case 0: return a == b; case 1: return a != b; case 2: return a <= b;
            case 3: return a >= b; case 4: return a < b;  default: return a > b;
            }
        }
        if (k == 0) return kstreq(l, right);
        if (k == 1) return !kstreq(l, right);
        return 0;
    }
    int ok, v = eval(c, &ok);
    return ok ? v != 0 : *c != 0;
}

/* key code -> name ("a", "up", "btnA", ...). Reads the rest of an arrow sequence. */
static void key_name(int c, int (*more)(void), char *out) {
    if (c == 033) {
        int b = more();
        if (b == '[') {
            int d = more();
            const char *n = d == 'A' ? "up" : d == 'B' ? "down" : d == 'C' ? "right" : d == 'D' ? "left" : "esc";
            kstrlcpy(out, n, 8); return;
        }
        kstrlcpy(out, "esc", 8); return;
    }
    if (c == KEY_BTN_A) { kstrlcpy(out, "btnA", 8); return; }
    if (c == KEY_BTN_B) { kstrlcpy(out, "btnB", 8); return; }
    if (c == '\r' || c == '\n') { kstrlcpy(out, "enter", 8); return; }
    if (c == ' ') { kstrlcpy(out, "space", 8); return; }
    out[0] = (char)c; out[1] = 0;
}
static int more_wait(void) {                 /* next byte of an escape sequence, ~50 ms max */
    uint32_t t = hal_millis();
    for (;;) { int c = kpoll(); if (c >= 0) return c; if (hal_millis() - t > 50) return -1; }
}

/* ---------- statements ---------- */
static void exec(char *s) {
    while (*s == ' ') s++;
    if (!*s || *s == '#') return;
    size_t n = kstrlen(s);
    if (s[n - 1] == ':' && !find_str(s, " ")) return;              /* label */

    /* print/printn keep the text exactly as written (after one space) */
    if (s[0] == 'p' && s[1] == 'r' && s[2] == 'i' && s[3] == 'n' && s[4] == 't') {
        int nl = 1; char *t = s + 5;
        if (*t == 'n') { nl = 0; t++; }
        if (*t == ' ' || !*t) {
            if (*t) t++;
            kputs(t);
            if (nl) kputs("\n");
            return;
        }
    }

    char *cmd = word(&s);
    if (kstreq(cmd, "set"))  { char *v = word1(&s); var_set(v, s); }
    else if (kstreq(cmd, "let")) {
        char *v = word(&s);
        if (*s == '=') s++;
        int ok, r = eval(s, &ok);
        if (!ok) err(eerr == 2 ? "division by zero" : "bad expression");
        else var_set_int(v, r);
    }
    else if (kstreq(cmd, "input")) {
        char *v = word(&s);
        if (*s) { kputs(s); kputs(" "); }
        char buf[VVAL];
        kreadline(buf, sizeof buf);
        var_set(v, buf);
    }
    else if (kstreq(cmd, "key") || kstreq(cmd, "inkey")) {
        char *v = word(&s), name[8] = "";
        int c = kstreq(cmd, "key") ? kgetc() : kpoll();
        if (c == 3) { stop = 1; return; }
        if (c >= 0) key_name(c, more_wait, name);
        var_set(v, name);
    }
    else if (kstreq(cmd, "at")) {
        int ok1, ok2, r = eval(word(&s), &ok1), c = eval(s, &ok2);
        if (!ok1 || !ok2) { err("usage: at row col"); return; }
        kprintf("\033[%d;%dH", r, c);
    }
    else if (kstreq(cmd, "cursor")) kputs(kstreq(s, "off") ? "\033[?25l" : "\033[?25h");
    else if (kstreq(cmd, "chr")) {
        char *v = word(&s); int ok, c = eval(s, &ok);
        char t[2] = { (char)(ok && c >= 32 && c < 127 ? c : ' '), 0 };
        var_set(v, t);
    }
    else if (kstreq(cmd, "ord")) { char *v = word1(&s); var_set_int(v, (unsigned char)s[0]); }
    else if (kstreq(cmd, "find")) {
        char *v = word(&s), *needle = word(&s);
        char *p = *needle ? find_str(s, needle) : 0;
        var_set_int(v, p ? (int)(p - s) + 1 : 0);
    }
    else if (kstreq(cmd, "mid")) {
        char *v = word(&s); int o1, o2;
        int start = eval(word(&s), &o1), len = eval(word1(&s), &o2);
        if (!o1 || !o2) { err("usage: mid var start len text"); return; }
        int n = (int)kstrlen(s);
        char t[VVAL]; int k = 0;
        for (int i = start - 1; i < start - 1 + len && i < n && k + 1 < VVAL; i++) if (i >= 0) t[k++] = s[i];
        t[k] = 0;
        var_set(v, t);
    }
    else if (kstreq(cmd, "if")) {
        char *t = find_str(s, " then ");
        char *g = find_str(s, " goto ");
        char *split = (t && (!g || t < g)) ? t : g;
        if (!split) { err("if needs 'then' or 'goto'"); return; }
        int is_goto = split == g;
        *split = 0;
        char *rest = split + 6;
        if (condition(s)) { if (is_goto) jump(word(&rest)); else exec(rest); }
    }
    else if (kstreq(cmd, "goto"))  jump(word(&s));
    else if (kstreq(cmd, "gosub")) {
        if (sp == 8) { err("gosub too deep"); return; }
        stack[sp++] = pc;
        jump(word(&s));
    }
    else if (kstreq(cmd, "return")) { if (!sp) err("return without gosub"); else pc = stack[--sp]; }
    else if (kstreq(cmd, "end"))   stop = 1;
    else if (kstreq(cmd, "rand")) {
        char *v = word(&s); int oa, ob;
        int a = eval(word(&s), &oa), b = eval(s, &ob);
        if (!oa || !ob || b < a) { err("usage: rand var min max"); return; }
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        var_set_int(v, a + (int)(rng % (uint32_t)(b - a + 1)));
    }
    else if (kstreq(cmd, "len")) { char *v = word(&s); var_set_int(v, (int)kstrlen(s)); }
    else if (kstreq(cmd, "sleep")) {
        int ok, ms = eval(s, &ok);
        uint32_t until = hal_millis() + (ok ? ms : 0);
        while ((int32_t)(until - hal_millis()) > 0) if (kbreak()) { kputs("^C\n"); stop = 1; return; }
    }
    else if (kstreq(cmd, "cls"))   hal_clear();
    else if (kstreq(cmd, "color")) {
        int ok, c = eval(s, &ok);
        if (!*s) kputs("\033[0m");
        else if (ok && c >= 0 && c <= 7) kprintf("\033[1;%dm", 30 + c);
    }
    else if (kstreq(cmd, "run"))   shell_exec(s);
    else if (kstreq(cmd, "http")) {
        static char page[512];
        char *v = word(&s);
        int n = hal_net_get(s, page, sizeof page - 1);
        if (n < 0) { var_set(v, ""); var_set("error", n == -1 ? "no network" : n == -404 ? "not found" : "download failed"); return; }
        char clean[VVAL]; size_t k = 0;        /* keep printable ASCII, first line only */
        for (int i = 0; i < n && k + 1 < sizeof clean; i++) {
            char c = page[i];
            if (c == '\n') break;
            if (c >= ' ' && c < 0x7f) clean[k++] = c;
        }
        clean[k] = 0;
        var_set(v, clean);
        var_set("error", "");
    }
    else err("unknown command");
}

int script_run(const char *src_in, const char *args) {
    static char src[8192];               /* private copy: the script may change files */
    static int running;
    if (running) { kputs("run: an app cannot start another app\n"); return -1; }
    kstrlcpy(src, src_in, sizeof src);
    running = 1;
    nlines = 0; nvars = 0; sp = 0; stop = 0;
    rng ^= hal_millis() * 2654435761u;
    for (const char *p = src; *p && nlines < MAX_LINES; ) {
        lines[nlines++] = p;
        while (*p && *p != '\n') p++;
        if (*p) p++;
    }
    var_set("args", args);
    var_set_int("cols", hal_cols());
    var_set_int("rows", hal_rows());
    int steps = 0;
    for (pc = 0; pc < nlines && !stop; pc++) {
        char raw[LINE], line[LINE];
        size_t k = 0;
        for (const char *p = lines[pc]; *p && *p != '\n' && *p != '\r' && k + 1 < LINE; p++) raw[k++] = *p;
        raw[k] = 0;
        interpolate(raw, line, sizeof line);
        exec(line);
        if (++steps % 64 == 0 && kbreak()) { kputs("^C\n"); stop = 1; }
    }
    kputs("\033[0m\033[?25h");
    running = 0;
    return 0;
}
