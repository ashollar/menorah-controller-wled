#pragma once
// The sensor recorder (Aharon, Jan 1, for testing): the sensors that were chosen, every 1, 5 or 30 seconds, in a file of its own, for the graphs on the Advanced page.
// So the graphs can go back 1 or 24 hours, also from before the page was opened. Only readings go in here, the log (logbook.h) keeps only what changes.

/*
 * Chosen under the graphs, POST /menorah rec=which re=seconds, see requests.h. Each start begins a new recording: the one before goes.
 * It ends by itself after REC_LASTS and at a restart. What it recorded stays, until the next start.
 * Each point: the time, then for each sensor that is on: voltage and current each as the average, the lowest and the highest since the point before, in mV and mA.
 * The lowest and highest are of pieces of 50 ms, so a short spike still shows. UV and light: what the sensor said last. Chip temperature: degrees C.
 * Time: seconds since 1970 as clock.h has it, or while it doesn't know the time, the seconds since the start with the top bit set.
 * Space: two files of at most REC_FILE, like the log: when the first is full it becomes the old one, and the old one goes. 512 KB each on the Nano, 64 KB on the regular ESP32.
 * Voltage and current: 16 bytes a point, so about 18 hours at 1 second on the Nano, or 4 days at 5. Everything: 25 bytes.
 * Points wait in memory and go to the file every 10 seconds, like the log.
 * GET /record?last=3600&points=300   the last hour, as at most 300 points (each the average, lowest and highest of the points in it), JSON for the graphs
 * GET /record?csv=1                   all of it as a table, for a spreadsheet
 */
constexpr uint32_t REC_LASTS = 24 * 3600000UL, REC_SAVE = 10000, REC_PIECE = 50; // ms
static const char REC_NOW[] = "/menorah-rec.bin", REC_OLD[] = "/menorah-rec-old.bin";
#ifdef CONFIG_IDF_TARGET_ESP32S3
constexpr size_t REC_FILE = 512 * 1024;
#else
constexpr size_t REC_FILE = 64 * 1024;
#endif
enum RecSensor : uint8_t { REC_VOLTS = 1, REC_AMPS = 2, REC_UV = 4, REC_TEMP = 8, REC_ALL = 15 };
constexpr uint32_t REC_MAGIC = 0x43455252;
struct RecHead { uint32_t magic; uint8_t mask, every, size, spare; }; // at the start of each file
static size_t recSize(uint8_t mask) { return 4 + (mask & REC_VOLTS ? 6 : 0) + (mask & REC_AMPS ? 6 : 0) + (mask & REC_UV ? 8 : 0) + (mask & REC_TEMP ? 1 : 0); }

struct Recording {
  uint8_t mask = 0, every = 5;       // mask 0 = it doesn't record
  uint32_t since = 0, pointAt = 0, pieceAt = 0, savedAt = 0; // ms
  MeterTotal from, piece;            // the start of this point, and of this piece of 50 ms
  float vLow = 0, vHigh = 0, aLow = 0, aHigh = 0;
  bool anyPiece = false;
  uint8_t buf[1024];                 // points that aren't in the file yet
  size_t used = 0;
  uint8_t keptMask = 0, keptEvery = 0; // what is in the files now, 0 = nothing
};
static Recording rec;
static portMUX_TYPE recLock = portMUX_INITIALIZER_UNLOCKED; // the page reads buf on another task

static long recLeft() { return rec.mask ? (long)((REC_LASTS - min((uint32_t)(millis() - rec.since), REC_LASTS)) / 1000) : -1; } // seconds, for the page. -1 = off

static void saveRec() {
  if (!rec.used) return;
  File file = WLED_FS.open(REC_NOW, "a");
  if (!file) return;
  if (!file.size()) { const RecHead h = {REC_MAGIC, rec.keptMask, rec.keptEvery, (uint8_t)recSize(rec.keptMask), 0}; file.write((const uint8_t*)&h, sizeof(h)); }
  portENTER_CRITICAL(&recLock);
  uint8_t copy[sizeof(rec.buf)];
  const size_t n = rec.used;
  memcpy(copy, rec.buf, n);
  portEXIT_CRITICAL(&recLock);
  const bool ok = file.write(copy, n) == n;
  const size_t size = file.size();
  file.close();
  if (!ok) return;
  portENTER_CRITICAL(&recLock);
  memmove(rec.buf, rec.buf + n, rec.used - n);
  rec.used -= n;
  portEXIT_CRITICAL(&recLock);
  if (size >= REC_FILE) { WLED_FS.remove(REC_OLD); WLED_FS.rename(REC_NOW, REC_OLD); }
}

static const char* recNames(uint8_t mask) {
  static char text[60];
  text[0] = 0;
  static const char* const NAMES[] = {"voltage", "current", "UV and light", "chip temperature"};
  for (int i = 0; i < 4; i++) if (mask >> i & 1) { if (text[0]) strlcat(text, ", ", sizeof(text)); strlcat(text, NAMES[i], sizeof(text)); }
  return text;
}

static void startRecording(uint8_t mask, uint8_t every) {
  saveRec();
  rec.used = 0;
  if (!mask) { if (rec.mask) note("recorder", "off, %s", "from the page"); rec.mask = 0; return; }
  WLED_FS.remove(REC_OLD); // a new recording
  WLED_FS.remove(REC_NOW);
  rec.mask = rec.keptMask = mask;
  rec.every = rec.keptEvery = every;
  rec.since = rec.pointAt = rec.pieceAt = rec.savedAt = millis();
  rec.from = rec.piece = meterTotal();
  rec.anyPiece = false;
  note("recorder", "on for 24 hours: %s, every %u s. About %lu hours fit", recNames(mask), (unsigned)every, (unsigned long)(2 * REC_FILE / recSize(mask) * every / 3600));
}

template <typename T> static void recPut(const T& v) { if (rec.used + sizeof(T) <= sizeof(rec.buf)) { memcpy(rec.buf + rec.used, &v, sizeof(T)); rec.used += sizeof(T); } }
static uint16_t clip16(float v) { return (uint16_t)constrain(lroundf(v), 0L, 65535L); }

static void runRecorder() {
  RecordAsk asked;
  if (nextRecording(asked)) startRecording(asked.mask, asked.every);
  if (!rec.mask) return;
  const uint32_t now = millis();
  if (now - rec.since >= REC_LASTS) { saveRec(); note("recorder", "off by itself, after 24 hours. What it recorded stays"); rec.mask = 0; return; }
  // pieces of 50 ms, for the lowest and highest
  if (now - rec.pieceAt >= REC_PIECE) {
    const MeterTotal t = meterTotal();
    const float v = milliVoltsBetween(rec.piece, t), a = milliAmpsBetween(rec.piece, t);
    if (v >= 0) {
      if (!rec.anyPiece) { rec.vLow = rec.vHigh = v; rec.aLow = rec.aHigh = a; rec.anyPiece = true; }
      rec.vLow = min(rec.vLow, v); rec.vHigh = max(rec.vHigh, v); rec.aLow = min(rec.aLow, a); rec.aHigh = max(rec.aHigh, a);
    }
    rec.piece = t;
    rec.pieceAt = now;
  }
  if (now - rec.pointAt >= rec.every * 1000UL) {
    const MeterTotal t = meterTotal();
    const float v = milliVoltsBetween(rec.from, t), a = milliAmpsBetween(rec.from, t);
    const uint32_t time = clockNow() ? clockNow() : 0x80000000UL | (millis() / 1000);
    portENTER_CRITICAL(&recLock);
    if (rec.used + recSize(rec.mask) <= sizeof(rec.buf)) {
      recPut(time);
      const bool has = v >= 0 && rec.anyPiece; // no meter or nothing new from it: 0
      if (rec.mask & REC_VOLTS) { recPut(clip16(has ? v : 0)); recPut(clip16(has ? rec.vLow : 0)); recPut(clip16(has ? rec.vHigh : 0)); }
      if (rec.mask & REC_AMPS) { recPut(clip16(has ? a : 0)); recPut(clip16(has ? rec.aLow : 0)); recPut(clip16(has ? rec.aHigh : 0)); }
      if (rec.mask & REC_UV) { recPut((uint32_t)max(0L, (long)uvNow)); recPut((uint32_t)max(0L, (long)lightNow)); }
      if (rec.mask & REC_TEMP) recPut((int8_t)constrain((int)lroundf(temperatureRead()), -40, 125));
    }
    portEXIT_CRITICAL(&recLock);
    rec.from = t;
    rec.pointAt += rec.every * 1000UL;
    if (now - rec.pointAt > 5000) rec.pointAt = now; // the loop stood still: no points to catch up
    rec.anyPiece = false;
  }
  if (now - rec.savedAt >= REC_SAVE || rec.used + recSize(rec.mask) > sizeof(rec.buf)) { rec.savedAt = now; saveRec(); }
}

// ---- reading it back. The points of both files and of memory, the oldest first
struct RecPoint { uint32_t time = 0; float v[3] = {0}, a[3] = {0}; uint32_t uv = 0, lux = 0; int temp = 0; };
static RecPoint recRead(const uint8_t* b, uint8_t mask) {
  RecPoint p;
  size_t i = 0;
  auto take = [&](void* to, size_t n) { memcpy(to, b + i, n); i += n; };
  take(&p.time, 4);
  uint16_t w;
  if (mask & REC_VOLTS) for (int k = 0; k < 3; k++) { take(&w, 2); p.v[k] = w; }
  if (mask & REC_AMPS) for (int k = 0; k < 3; k++) { take(&w, 2); p.a[k] = w; }
  if (mask & REC_UV) { take(&p.uv, 4); take(&p.lux, 4); }
  if (mask & REC_TEMP) { int8_t t; take(&t, 1); p.temp = t; }
  return p;
}

struct RecSource { File file[2]; size_t left[2] = {0, 0}; std::vector<uint8_t> rest; size_t restAt = 0; uint8_t mask = 0, every = 0, size = 4; };
static void openRec(RecSource& s) { // what there is now
  const char* const names[2] = {REC_OLD, REC_NOW};
  for (int i = 0; i < 2; i++) {
    if (!WLED_FS.exists(names[i]) || !(s.file[i] = WLED_FS.open(names[i], "r"))) continue;
    RecHead h;
    if (s.file[i].read((uint8_t*)&h, sizeof(h)) != sizeof(h) || h.magic != REC_MAGIC || h.size != recSize(h.mask)) { s.file[i].close(); continue; }
    if (s.mask && (h.mask != s.mask || h.every != s.every)) { s.left[0] = 0; } // an older recording: only the newest counts
    s.mask = h.mask; s.every = h.every; s.size = h.size;
    s.left[i] = (s.file[i].size() - sizeof(h)) / h.size * h.size;
  }
  portENTER_CRITICAL(&recLock);
  s.rest.assign(rec.buf, rec.buf + rec.used);
  portEXIT_CRITICAL(&recLock);
  if (!s.mask) { s.mask = rec.keptMask; s.every = rec.keptEvery; s.size = recSize(s.mask); }
  if (!s.mask) s.rest.clear();
}
static size_t recCount(const RecSource& s) { return (s.left[0] + s.left[1] + s.rest.size()) / s.size; }
static void recSkip(RecSource& s, size_t points) {
  size_t bytes = points * s.size;
  for (int i = 0; i < 2 && bytes; i++) { const size_t n = min(bytes, s.left[i]); if (n) { s.file[i].seek(s.file[i].position() + n); s.left[i] -= n; bytes -= n; } }
  s.restAt = min(bytes, s.rest.size());
}
static bool recNext(RecSource& s, uint8_t* to) {
  for (int i = 0; i < 2; i++) if (s.left[i]) { s.left[i] -= s.size; if (s.file[i].read(to, s.size) == s.size) return true; s.left[i] = 0; }
  if (s.restAt + s.size > s.rest.size()) return false;
  memcpy(to, s.rest.data() + s.restAt, s.size);
  s.restAt += s.size;
  return true;
}

static String recTime(uint32_t t) { // as the log writes it
  char text[24];
  if (t & 0x80000000UL) { t &= 0x7FFFFFFF; snprintf(text, sizeof(text), "+%lu:%02lu:%02lu", (unsigned long)(t / 3600), (unsigned long)(t / 60 % 60), (unsigned long)(t % 60)); return text; }
  const int64_t local = (int64_t)t + (shared.zone != NO_ZONE ? shared.zone * 60 : 0);
  int y, m, d;
  dateOf(local / 86400, y, m, d);
  const int s = local % 86400;
  snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d:%02d", y, m, d, s / 3600, s / 60 % 60, s % 60);
  return text;
}

static void sendRecord(AsyncWebServerRequest* request) {
  auto s = std::make_shared<RecSource>();
  openRec(*s);
  if (request->hasArg("csv")) { // all of it, a line at a time
    struct Csv { bool head = true; std::string line; size_t at = 0; };
    auto c = std::make_shared<Csv>();
    AsyncWebServerResponse* r = request->beginChunkedResponse("text/csv; charset=utf-8", [s, c](uint8_t* to, size_t room, size_t) -> size_t {
      size_t n = 0;
      while (n < room) {
        if (c->at >= c->line.size()) {
          c->line.clear(); c->at = 0;
          char part[160];
          if (c->head) {
            c->head = false;
            c->line = "time";
            if (s->mask & REC_VOLTS) c->line += ",mV,mV lowest,mV highest";
            if (s->mask & REC_AMPS) c->line += ",mA,mA lowest,mA highest";
            if (s->mask & REC_UV) c->line += ",UV,lux";
            if (s->mask & REC_TEMP) c->line += ",chip C";
            c->line += "\n";
          } else {
            uint8_t b[32];
            if (!recNext(*s, b)) break;
            const RecPoint p = recRead(b, s->mask);
            c->line = recTime(p.time).c_str();
            if (s->mask & REC_VOLTS) { snprintf(part, sizeof(part), ",%.0f,%.0f,%.0f", p.v[0], p.v[1], p.v[2]); c->line += part; }
            if (s->mask & REC_AMPS) { snprintf(part, sizeof(part), ",%.0f,%.0f,%.0f", p.a[0], p.a[1], p.a[2]); c->line += part; }
            if (s->mask & REC_UV) { snprintf(part, sizeof(part), ",%lu,%lu", (unsigned long)p.uv, (unsigned long)p.lux); c->line += part; }
            if (s->mask & REC_TEMP) { snprintf(part, sizeof(part), ",%d", p.temp); c->line += part; }
            c->line += "\n";
          }
        }
        const size_t k = min(room - n, c->line.size() - c->at);
        memcpy(to + n, c->line.data() + c->at, k);
        n += k; c->at += k;
      }
      return n;
    });
    r->addHeader("Cache-Control", "no-store");
    if (request->hasArg("dl") && goodFileName(request->arg("dl"))) asFile(r, request->arg("dl").c_str());
    request->send(r);
    return;
  }
  // the last seconds, as at most so many points
  const uint32_t last = constrain(strtoul(request->hasArg("last") ? request->arg("last").c_str() : "600", nullptr, 10), 10UL, 7UL * 86400);
  const int most = constrain((int)strtol(request->hasArg("points") ? request->arg("points").c_str() : "300", nullptr, 10), 10, 300);
  const size_t all = recCount(*s), want = s->every ? min(all, (size_t)(last / s->every + 1)) : 0;
  recSkip(*s, all - want);
  String text;
  char part[160];
  snprintf(part, sizeof(part), "{\"on\":%d,\"left\":%ld,\"mask\":%u,\"every\":%u,\"points\":%u,\"rows\":[", rec.mask ? 1 : 0, recLeft(), s->mask, s->every, (unsigned)want);
  text = part;
  struct Sum { uint32_t time = 0; double v = 0, a = 0, uv = 0, lux = 0, temp = 0; float vLow = 1e9f, vHigh = 0, aLow = 1e9f, aHigh = 0; int n = 0; } sum;
  size_t i = 0, rows = 0;
  uint8_t b[32];
  auto flush = [&]() {
    if (!sum.n) return;
    snprintf(part, sizeof(part), "%s[%lu,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.1f]", rows++ ? "," : "", (unsigned long)sum.time, sum.v / sum.n, sum.vLow, sum.vHigh, sum.a / sum.n, sum.aLow, sum.aHigh, sum.uv / sum.n, sum.lux / sum.n, sum.temp / sum.n);
    text += part;
    sum = Sum();
  };
  int bucket = -1;
  while (recNext(*s, b)) {
    const RecPoint p = recRead(b, s->mask);
    const int here = want ? (int)(i++ * most / want) : 0;
    if (here != bucket) { flush(); bucket = here; }
    sum.time = p.time; sum.v += p.v[0]; sum.a += p.a[0]; sum.uv += p.uv; sum.lux += p.lux; sum.temp += p.temp;
    sum.vLow = min(sum.vLow, p.v[1]); sum.vHigh = max(sum.vHigh, p.v[2]); sum.aLow = min(sum.aLow, p.a[1]); sum.aHigh = max(sum.aHigh, p.a[2]);
    sum.n++;
  }
  flush();
  text += "]}";
  sendFresh(request, 200, "application/json", text.c_str());
}
