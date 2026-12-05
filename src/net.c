/* Online play: a tiny MQTT 3.1.1 client (QoS 0 only).
   Both players connect to the same free public MQTT server and send each other small
   messages on topics named after the room code. The desktop game connects over TCP
   (port 1883), the browser over a secure WebSocket (port 8884). The server passes the
   messages on, so the website and the Windows app can play together. */

#define NET_HOST "broker.hivemq.com"
#define NET_PORT 1883
#define NET_WSURL "wss://broker.hivemq.com:8884/mqtt"

/* ---------- transport: WebSocket in the browser, TCP socket on the desktop ---------- */
#ifdef __EMSCRIPTEN__
EM_JS(int, js_ws_open, (const char *url), {
    try {
        if (!Module.pqws) Module.pqws = [];
        var id = Module.pqws.length;
        var c = { q: [], st: 0, ws: new WebSocket(UTF8ToString(url), ['mqtt']) };
        c.ws.binaryType = 'arraybuffer';
        c.ws.onopen = function () { c.st = 1; };
        c.ws.onerror = function () { c.st = -1; };
        c.ws.onclose = function () { c.st = -1; };
        c.ws.onmessage = function (e) { c.q.push(new Uint8Array(e.data)); };
        Module.pqws.push(c);
        return id;
    } catch (e) { return -1; }
});
EM_JS(int, js_ws_status, (int id), { var c = Module.pqws && Module.pqws[id]; return c ? c.st : -1; });
EM_JS(int, js_ws_send, (int id, const void *p, int n), {
    var c = Module.pqws && Module.pqws[id];
    if (!c || c.ws.readyState !== 1) return 0;
    c.ws.send(HEAPU8.slice(p, p + n)); return 1;
});
EM_JS(int, js_ws_recv, (int id, void *p, int max), {
    var c = Module.pqws && Module.pqws[id];
    if (!c) return -1;
    var n = 0;
    while (c.q.length && n < max) {
        var a = c.q[0], take = Math.min(a.length, max - n);
        HEAPU8.set(a.subarray(0, take), p + n); n += take;
        if (take < a.length) { c.q[0] = a.subarray(take); break; }
        c.q.shift();
    }
    if (n == 0 && c.st < 0) return -1;
    return n;
});
EM_JS(void, js_ws_close, (int id), {
    var c = Module.pqws && Module.pqws[id];
    if (c) { try { c.ws.close(); } catch (e) {} c.st = -1; c.q = []; }
});
static int tp_open(void) { return js_ws_open(NET_WSURL); }
static int tp_status(int h) { return js_ws_status(h); }
static int tp_send(int h, const void *p, int n) { return js_ws_send(h, p, n); }
static int tp_recv(int h, void *p, int max) { return js_ws_recv(h, p, max); }
static void tp_close(int h) { js_ws_close(h); }
#else
int ns_open(const char *host, int port);
int ns_status(int h);
int ns_send(int h, const void *p, int n);
int ns_recv(int h, void *p, int max);
void ns_close(int h);
static int tp_open(void) { return ns_open(NET_HOST, NET_PORT); }
static int tp_status(int h) { return ns_status(h); }
static int tp_send(int h, const void *p, int n) { return ns_send(h, p, n); }
static int tp_recv(int h, void *p, int max) { return ns_recv(h, p, max); }
static void tp_close(int h) { ns_close(h); }
#endif

/* ---------- MQTT ---------- */
enum { NC_OFF, NC_CONNECTING, NC_WAITACK, NC_READY, NC_ERROR };
typedef void (*NetMsgFn)(const u8 *data, int n);
typedef void (*NetTopicFn)(const char *topic, const u8 *data, int n);
typedef struct {
    int h, st;
    Uint32 t0, lastTx;
    u8 rx[16384]; int rxN;
    char sub[64], pub[64], cid[32];
    NetMsgFn onmsg;
    NetTopicFn ontopic;
    char err[80];
} NetConn;

static int mq_put_str(u8 *o, const char *s) { int n = (int)strlen(s); o[0] = (u8)(n >> 8); o[1] = (u8)n; memcpy(o + 2, s, n); return n + 2; }
static int mq_put_len(u8 *o, int len) { int k = 0; do { u8 b = len % 128; len /= 128; if (len) b |= 128; o[k++] = b; } while (len); return k; }
static int mq_packet(NetConn *c, u8 type, const u8 *body, int n) {
    u8 buf[1200]; if (n > 1100) return 0;
    int k = 0; buf[k++] = type; k += mq_put_len(buf + k, n); memcpy(buf + k, body, n); k += n;
    if (!tp_send(c->h, buf, k)) { c->st = NC_ERROR; snprintf(c->err, sizeof c->err, "Verbinding verbroken"); return 0; }
    c->lastTx = SDL_GetTicks();
    return 1;
}
static void net_open(NetConn *c, const char *subTopic, const char *pubTopic, NetMsgFn fn) {
    memset(c, 0, sizeof *c);
    snprintf(c->sub, sizeof c->sub, "%s", subTopic);
    snprintf(c->pub, sizeof c->pub, "%s", pubTopic);
    snprintf(c->cid, sizeof c->cid, "pq%08x%04x", (unsigned)rnd(), (unsigned)(SDL_GetTicks() & 0xffff));
    c->onmsg = fn;
    c->h = tp_open();
    c->t0 = SDL_GetTicks();
    if (c->h < 0) { c->st = NC_ERROR; snprintf(c->err, sizeof c->err, "Geen internet of server niet gevonden"); return; }
    c->st = NC_CONNECTING;
}
static void net_close(NetConn *c) {
    if (c->st == NC_READY) { u8 z = 0; (void)z; u8 b[2] = {0xE0, 0x00}; tp_send(c->h, b, 2); }
    if (c->st != NC_OFF && c->h >= 0) tp_close(c->h);
    c->st = NC_OFF; c->h = -1;
}
static int net_publish(NetConn *c, const void *data, int n) {
    if (c->st != NC_READY) return 0;
    u8 b[1100]; int k = mq_put_str(b, c->pub);
    if (k + n > (int)sizeof b) return 0;
    memcpy(b + k, data, n);
    return mq_packet(c, 0x30, b, k + n);
}
/* publish to any topic; retain = the server keeps it for everyone who subscribes later */
static int net_publish_to(NetConn *c, const char *topic, const void *data, int n, int retain) {
    if (c->st != NC_READY) return 0;
    u8 b[1100]; int k = mq_put_str(b, topic);
    if (k + n > (int)sizeof b) return 0;
    memcpy(b + k, data, n);
    return mq_packet(c, retain ? 0x31 : 0x30, b, k + n);
}
static void net_handle(NetConn *c, u8 type, const u8 *p, int n) {
    switch (type >> 4) {
    case 2: /* CONNACK */
        if (n >= 2 && p[1] == 0) {
            c->st = NC_READY;
            u8 b[96]; int k = 0; b[k++] = 0; b[k++] = 1; k += mq_put_str(b + k, c->sub); b[k++] = 0;
            mq_packet(c, 0x82, b, k);
        } else { c->st = NC_ERROR; snprintf(c->err, sizeof c->err, "Server weigert de verbinding"); }
        break;
    case 3: { /* PUBLISH (QoS 0) */
        if (n < 2) break;
        int tl = (p[0] << 8) | p[1];
        int off = 2 + tl + (((type >> 1) & 3) ? 2 : 0);
        if (off <= n && c->onmsg) c->onmsg(p + off, n - off);
        if (off <= n && c->ontopic && tl < 120) { char t[128]; memcpy(t, p + 2, tl); t[tl] = 0; c->ontopic(t, p + off, n - off); }
        break; }
    default: break; /* SUBACK, PINGRESP */
    }
}
/* call every frame */
static void net_pump(NetConn *c) {
    if (c->st == NC_OFF || c->st == NC_ERROR) return;
    Uint32 now = SDL_GetTicks();
    if (c->st == NC_CONNECTING) {
        int s = tp_status(c->h);
        if (s < 0) { c->st = NC_ERROR; snprintf(c->err, sizeof c->err, "Kan de server niet bereiken"); return; }
        if (s == 0) { if (now - c->t0 > 12000) { c->st = NC_ERROR; snprintf(c->err, sizeof c->err, "Server reageert niet"); } return; }
        u8 b[64]; int k = 0;
        k += mq_put_str(b + k, "MQTT"); b[k++] = 4; b[k++] = 0x02; b[k++] = 0; b[k++] = 60;
        k += mq_put_str(b + k, c->cid);
        mq_packet(c, 0x10, b, k);
        c->st = NC_WAITACK; c->t0 = now;
        return;
    }
    if (c->st == NC_WAITACK && now - c->t0 > 12000) { c->st = NC_ERROR; snprintf(c->err, sizeof c->err, "Server reageert niet"); return; }
    for (;;) {
        if (c->rxN >= (int)sizeof c->rx) break;   /* full: parse first, read the rest next frame */
        int r = tp_recv(c->h, c->rx + c->rxN, (int)sizeof c->rx - c->rxN);
        if (r < 0) { c->st = NC_ERROR; snprintf(c->err, sizeof c->err, "Verbinding verbroken"); return; }
        if (r == 0) break;
        c->rxN += r;
    }
    int pos = 0;
    while (c->rxN - pos >= 2) {
        int len = 0, mul = 1, k = 1, ok = 0;
        while (pos + k < c->rxN && k <= 4) { u8 b = c->rx[pos + k]; len += (b & 127) * mul; mul *= 128; k++; if (!(b & 128)) { ok = 1; break; } }
        if (!ok || pos + k + len > c->rxN) break;
        net_handle(c, c->rx[pos], c->rx + pos + k, len);
        if (c->st == NC_ERROR || c->st == NC_OFF) return;
        pos += k + len;
    }
    if (pos) { memmove(c->rx, c->rx + pos, c->rxN - pos); c->rxN -= pos; }
    else if (c->rxN >= (int)sizeof c->rx) c->rxN = 0;   /* one packet bigger than the buffer: drop it */
    if (c->st == NC_READY && now - c->lastTx > 25000) { u8 b[1]; mq_packet(c, 0xC0, b, 0); }
}
