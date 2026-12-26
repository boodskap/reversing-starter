// Runs the real sketch against a pretend panel: two contactors with their interlock, wired end
// switches, and a gate that moves.
#include "reversing_starter.ino"

#include <cstdio>
#include <functional>
#include <vector>

uint32_t fakeTicks = 5000;
uint8_t fakeLevel[8] = {};
FakePower fakePower = {1};
FakeAdc fakeAdc;
FakeExpander expanderChip;
FakeConverter converterChip;
FakeSpi SPI;
std::map<uint8_t, int32_t> fakeSettings;

static int bad = 0, done = 0;
#define CHECK(x) (++done, (x) ? 0 : (++bad, printf("FAILED line %d: %s\n", __LINE__, #x)))

// ---------- The panel. Index 0 is forward, 1 is backward ----------
struct Panel {
  bool remote = true, trip = false, phases = true, control = true, redButton = false, green[2] = {};
  bool in[2] = {}, welded[2] = {}, poleWelded = false, startStuck[2] = {}, auxOpen[2] = {}, startWireOff[2] = {};
  bool ends = true, endBroken[2] = {}, endStuck[2] = {}, swapped = false;  // swapped: two motor wires changed over
  double place = 50, speed = 1;   // percent of the way, and percent a second
  double amps = 8;
  int lag = 20;                   // milliseconds that a contactor takes
  int late[2] = {};               // a contactor's coil has been on or off for so long, in milliseconds
  int k4 = 0, k3 = 0, k6[2] = {};
  bool wireOff = false;           // the 24 V wire to all contacts is loose. The unit itself has its supply
  bool coilContactStuck = false;  // the end switches' contacts in the coil circuits don't open
  bool radioBusy = false, clampOff = false, receiver = true;
  double charge = 0;
  uint8_t lastPermit = 0;
  int starts = 0, both = 0, crash = 0;
  bool wasStart = false;
} p;

bool endSwitchClosed(int way) { return !p.ends || p.endStuck[way] || (!p.endBroken[way] && (way ? p.place > 0 : p.place < 100)); }
bool running() { return p.in[0] || p.in[1]; }

int16_t fakeClamp() {
  if (p.clampOff) return 0;
  const double volts = running() || p.poleWelded ? p.amps / 30 * 1.41421356 * sin(2 * M_PI * 50 * fakeTicks / 1024.0) : 0;
  return int16_t((1.65 + volts) * 4096 / 3.6);
}
int16_t fakeInput(int which) {
  const bool volts = fakePower.USBREGSTATUS && !p.wireOff;  // the 24 V
  const bool closed = which == 0 ? p.in[1] && !p.auxOpen[1] : which < 3 && p.k6[which - 1] > 0;
  return which == 3 ? 2048 : volts && closed ? 90 : 4090;
}
void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin == D6 && level == LOW) expanderChip.select();
  if (pin == D7 && level != p.lastPermit) {  // only a change brings charge
    p.lastPermit = level;
    if (level) p.charge += (1 - p.charge) * 0.2;
  }
  fakeLevel[pin] = level;
}

// No start relay may be switched on for a moment while the expander is being written
bool wasOut[2] = {};
void afterByte() {
  const bool out[2] = {expanderChip.pinB(4), expanderChip.pinA(1)};
  for (int w = 0; w < 2; w++) {
    if (out[w] && !wasOut[w]) CHECK(drive.wanted() == (w ? motor::Way::kBackward : motor::Way::kForward));
    wasOut[w] = out[w];
  }
}

// One tick of the wiring in docs/wiring_diagram.pdf
void wiring() {
  const bool volts = fakePower.USBREGSTATUS && !p.wireOff;  // the relays hang on the same wire
  p.charge *= 1 - 1 / 480.0;
  const bool k1 = p.charge > 0.4 && volts;
  const bool out[2] = {expanderChip.pinB(4), expanderChip.pinA(1)};
  const bool any = out[0] || out[1];
  if (out[0] && out[1]) p.both++;
  if (any && !p.wasStart) p.starts++;
  p.wasStart = any;
  const bool before = p.control && p.phases && !p.trip && !p.redButton;
  const bool x = before && (!p.remote || k1);  // the point where Local and Remote meet again
  bool coil[2];
  for (int w = 0; w < 2; w++) {
    const bool k = p.startStuck[w] || (out[w] && volts && !p.startWireOff[w]);
    const bool y = (x && (p.in[w] || p.green[w])) || (before && p.remote && k1 && k);
    coil[w] = y && !p.in[!w] && (p.coilContactStuck || endSwitchClosed(w));
  }
  if (coil[0] && coil[1]) coil[1] = false;  // the mechanical interlock: one of them wins
  for (int w = 0; w < 2; w++) {
    if (coil[w] == p.in[w]) p.late[w] = 0;
    else if (++p.late[w] > p.lag && !(p.in[w] && p.welded[w])) p.in[w] = coil[w];
  }
  if (p.in[0] && p.in[1]) p.crash++;
  const int turns = (p.in[0] ? 1 : p.in[1] ? -1 : 0) * (p.swapped ? -1 : 1);
  p.place += turns * p.speed / 1024;
  // Relays let go some milliseconds late
  auto relay = [](int& r, bool on, int ms) { r = on ? ms : r > 0 ? r - 1 : 0; };
  relay(p.k4, p.control && p.phases, 25);
  relay(p.k3, p.control && p.phases && !p.trip, 12);
  for (int w = 0; w < 2; w++) relay(p.k6[w], p.control && endSwitchClosed(w), 30);
  expanderChip.reg[0x13] = volts ? uint8_t(~((p.remote ? 1 : 0) | (p.in[0] && !p.auxOpen[0] ? 2 : 0) | (p.k3 ? 4 : 0) | (p.k4 ? 8 : 0))) : 0xFF;
}

// What happens when, in milliseconds from the start
struct Finished {};
struct Step { uint32_t ms; std::function<void()> what; };
std::vector<Step> plan;
size_t nextStep = 0;
uint32_t begunAt = 0;
bool radioPartStuck = false;
void vTaskDelay(uint32_t ticks) {
  if (!radioPartStuck) radioPartRuns();
  if (expanderChip.selectsConverter()) CHECK(!"the converter was left selected");
  for (uint32_t i = 0; i < ticks; i++) {
    fakeTicks++;
    wiring();
    fakeLevel[D4] = p.radioBusy && fakeTicks % 7 ? LOW : HIGH;
  }
  const uint32_t ms = uint64_t(fakeTicks - begunAt) * 1000 / 1024;
  if (p.receiver && ms % 60000 == 0) reported(true);
  while (nextStep < plan.size() && ms >= plan[nextStep].ms) plan[nextStep++].what();
  if (nextStep == plan.size()) throw Finished();
}

sensorlink::UnitReply ask(uint8_t action, int way = 0) {
  sensorlink::UnitOrder o;
  o.action = action;
  if (way) o.with.add(sensorlink::kDirectionSet, way);
  sensorlink::UnitReply r;
  r.result = sensorlink::kOrderRefused;
  r.why = sensorlink::kCannotDoThat;
  obeyOrder(o, r);
  return r;
}
sensorlink::UnitReply go(int way) { return ask(sensorlink::kStart, way); }
bool taken(const sensorlink::UnitReply& r) { return r.result == sensorlink::kOrderTaken; }
int32_t value(uint8_t code, int32_t none = -999) {
  sensorlink::Report r;
  measure(r, 25);
  CHECK(r.values.count <= 12);
  return r.values.get(code, none);
}

void play(std::vector<Step> steps) {
  plan = steps;
  nextStep = 0;
  begunAt = fakeTicks;
  drive = motor::Reversing();
  inputs = motor::Inputs();
  ways = motor::WayInputs();
  contactsLost = true;
  motorNow = 0;
  lastWhy = 0;
  expanderChip = FakeExpander();
  setup();
  try { motorTask(nullptr); } catch (Finished&) {}
  CHECK(p.both == 0);
  CHECK(p.crash == 0);
  p = Panel();
  fakePower.USBREGSTATUS = 1;
  converterChip.there = true;
}

int main() {
  using namespace sensorlink;
  fakeSettings[kMotorMa] = 8000;

  // Forward, stop, the pause, backward
  play({{0, [] { CHECK(go(1).why == kUnitFault); }},
        {500, [] { CHECK(go(1).why == kBeforeReversing); CHECK(go(-1).waitS >= 9); CHECK(value(kRunning) == 0); CHECK(value(kDirection) == 0); CHECK(value(kAtEnd) == 0);
                   CHECK(value(kTripped) == 0); CHECK(value(kSupplyFault) == 0); CHECK(value(kSensorFault) == 0); CHECK(p.starts == 0); }},
        {11000, [] { CHECK(ask(kStart).why == kCannotDoThat); CHECK(value(kRefusedWhy) == kCannotDoThat); CHECK(taken(go(1))); CHECK(go(1).why == kAlreadyRunning); }},
        {13000, [] { CHECK(p.in[0]); CHECK(p.starts == 1); CHECK(reportNow()); CHECK(value(kRunning) == 1); CHECK(value(kDirection) == 1); CHECK(!reportNow());
                     CHECK(value(kRefusedWhy) == 0); CHECK(abs(value(kCurrent) - 8000) < 160); CHECK(unitState() == (kStateRunning | kStateRemote)); }},
        {20000, [] { CHECK(taken(ask(kStop))); }},
        {21000, [] { CHECK(!running()); CHECK(value(kDirection) == 0); CHECK(value(kNotObeyed) == 0); CHECK(go(-1).why == kBeforeReversing); CHECK(go(1).why == kResting); }},
        {31000, [] { CHECK(taken(go(-1))); }},
        {33000, [] { CHECK(p.in[1]); CHECK(value(kDirection) == -1); CHECK(value(kRunning) == 1); CHECK(value(kNotObeyed) == 0); CHECK(ask(kStop).result == kOrderTaken); }},
        {34000, [] { CHECK(!running()); }}});

  // Asked the other way while it runs: it only stops, and somebody has to ask again
  play({{11000, [] { go(1); }}, {15000, [] { const auto r = go(-1); CHECK(r.result == kOrderRefused); CHECK(r.why == kBeforeReversing); CHECK(r.waitS == 10); }},
        {16000, [] { CHECK(!running()); }}, {40000, [] { CHECK(!running()); CHECK(p.starts == 1); CHECK(taken(go(-1))); }}, {42000, [] { CHECK(p.in[1]); }}});

  // To the end and back. An end is no fault, and nobody has to go there
  for (int w : {1, -1})
    play({{100, [w] { p.place = w > 0 ? 95 : 5; }}, {11000, [w] { CHECK(taken(go(w))); }},
          {20000, [w] { CHECK(!running()); CHECK(value(kAtEnd) == w); CHECK(value(kNotObeyed) == 0); CHECK(value(kRefusedWhy) == 0); CHECK(!control.permit()); }},
          {30000, [w] { CHECK(go(w).why == kLimitReached); CHECK(taken(go(-w))); }},
          {42000, [w] { CHECK(running()); CHECK(value(kAtEnd) == 0); CHECK(value(kDirection) == -w); CHECK(value(kNotObeyed) == 0); }}});

  // Two motor wires changed over: it moves the wrong way. From the middle the wrong switch shows it,
  // from an end the time does
  play({{100, [] { p.swapped = true; p.place = 5; }}, {11000, [] { CHECK(taken(go(1))); }},
        {17500, [] { CHECK(!running()); CHECK(p.place > -1); }}, {21000, [] { CHECK(value(kNotObeyed) == 1); CHECK(go(1).why == kStoppedHere); CHECK(go(-1).why == kStoppedHere); }}});
  play({{100, [] { p.swapped = true; p.place = 0; }}, {11000, [] { CHECK(taken(go(1))); }}, {15000, [] { CHECK(p.in[0]); }}, {22500, [] { CHECK(!running()); CHECK(value(kNotObeyed) == 1); }}});

  // A stuck start relay is found at the next start, whichever way that goes, and stops nothing else
  for (int stuck = 0; stuck < 2; stuck++)
    for (int w : {1, -1})
      play({{100, [stuck] { p.startStuck[stuck] = true; }}, {10900, [] { CHECK(!running()); }}, {11000, [w] { CHECK(taken(go(w))); }},
            {11800, [] { CHECK(!running()); CHECK(fabs(p.place - 50) < 0.6); CHECK(p.starts == 0); }}, {25000, [w] { CHECK(!running()); CHECK(value(kNotObeyed) == 1); CHECK(go(w).why == kStoppedHere); p.remote = false; }},
            {27000, [] { CHECK(value(kNotObeyed) == 0); CHECK(!running()); }}});

  // From an end the check at the start can't see that the relay for this end is stuck. At the other end the motor
  // is thrown round for a moment, as long as the permit relay takes to let go. Then it is known, and stays off.
  for (int w : {1, -1})
    for (int button = 0; button < 2; button++)
      play({{100, [w, button] { p.place = w > 0 ? 0 : 100; p.speed = 10; (button ? p.green : p.startStuck)[w > 0] = true; }}, {11000, [w] { CHECK(taken(go(w))); }},
            {15000, [w] { CHECK(p.in[w < 0]); CHECK(value(kNotObeyed) == 0); }},
            {30000, [w] { CHECK(!running()); CHECK(value(kNotObeyed) == 1); CHECK(p.place > 0 && p.place < 100); CHECK(go(-w).why == kStoppedHere); CHECK(go(w).why == kStoppedHere); }}});
  // The expander's answers fail for a moment: the motor stops, and that is not taken for a stuck relay
  play({{11000, [] { go(1); }}, {14000, [] { converterChip.there = false; }}, {14350, [] { converterChip.there = true; }}, {30000, [] { CHECK(!running()); CHECK(value(kNotObeyed) == 0); }}});

  // A broken wire to a start relay: nothing moves
  play({{11000, [] { p.startWireOff[1] = true; CHECK(taken(go(-1))); }}, {18000, [] { CHECK(!running()); CHECK(p.place == 50); CHECK(value(kNotObeyed) == 1); }}});

  // Things that stop it. It stays off when they are gone
  for (int k = 0; k < 8; k++)
    for (int w : {1, -1})
      play({{11000, [w] { go(w); }},
            {13000, [k] { CHECK(running());
        if (k == 0) p.trip = true;
        if (k == 1) p.phases = false;
        if (k == 2) p.redButton = true;
        if (k == 3) converterChip.there = false;
        if (k == 4) p.amps = 40;
        if (k == 5) { p.receiver = false; p.speed = 0.01; }
        if (k == 6) p.control = false;
        if (k == 7) fakePower.USBREGSTATUS = 0; }},
            {k < 4 || k > 5 ? 14200u : k == 4 ? 16500u : 312000u, [k] { CHECK(!running()); CHECK(!control.permit()); CHECK(p.charge < 0.4);
        CHECK(value(kSensorFault) == (k == 3)); CHECK(value(kJammed) == (k == 4)); CHECK(value(kSupplyFault, 0) == (k == 1 || k == 6)); CHECK(value(kTripped, 0) == (k == 0)); CHECK(value(kNotObeyed) == 0); }},
            {k == 5 ? 316000u : 18000u, [] { p.trip = p.redButton = false; p.phases = p.control = p.receiver = true; p.amps = 8; converterChip.there = true; fakePower.USBREGSTATUS = 1; }},
            {k == 5 ? 340000u : 40000u, [k, w] { CHECK(!running()); const auto r = go(w); if (k == 0 || k == 2 || k == 4) CHECK(r.why == kStoppedHere); else CHECK(taken(r)); }}});

  // The red button is only tapped, with either start relay stuck since the last start: it stays off
  for (int stuck = 0; stuck < 2; stuck++)
    play({{11000, [] { go(1); }}, {14000, [stuck] { p.startStuck[stuck] = true; p.redButton = true; }}, {14100, [] { p.redButton = false; }},
          {15500, [] { CHECK(!running()); CHECK(p.place < 55); }}, {30000, [] { CHECK(!running()); CHECK(go(1).why == kStoppedHere); p.remote = false; }},
          {32000, [] { p.remote = true; p.startStuck[0] = p.startStuck[1] = false; }}, {33000, [] { CHECK(taken(go(1))); }}, {34000, [] { CHECK(p.in[0]); }}});

  // A contactor sticks: it is reported, and the other one can't be started
  play({{11000, [] { go(1); }}, {13000, [] { p.welded[0] = true; ask(kStop); }}, {20000, [] { CHECK(p.in[0]); CHECK(value(kNotObeyed) == 1); CHECK(value(kDirection) == 1); CHECK(go(-1).why == kStillStopping); }},
        {30000, [] { CHECK(go(-1).why == kStillStopping); CHECK(p.starts == 1); }}});
  // Only one pole of it sticks: the contact says off, but the clamp sees the current
  play({{11000, [] { go(1); }}, {13000, [] { p.poleWelded = true; ask(kStop); }}, {30000, [] { CHECK(!p.in[0]); CHECK(value(kRunning) == 1); CHECK(value(kNotObeyed) == 1); CHECK(go(-1).why == kStillStopping); }}});

  // The contact of a contactor breaks
  for (int w : {1, -1})
    play({{100, [w] { p.auxOpen[w < 0] = true; }}, {11000, [w] { go(w); }}, {17500, [] { CHECK(!running()); CHECK(value(kNotObeyed) == 1); }}});

  // A wire of an end switch breaks: no way there, and a fault when both are gone
  play({{100, [] { p.endBroken[0] = true; }}, {11000, [] { CHECK(go(1).why == kLimitReached); p.endBroken[1] = true; }},
        {12000, [] { CHECK(go(1).why == kUnitFault); CHECK(value(kSensorFault) == 1); CHECK(value(kAtEnd) == -999); CHECK(p.starts == 0); }}});
  // An end switch never opens: the longest run ends it
  play({{100, [] { p.endStuck[0] = true; p.speed = 2; }}, {11000, [] { go(1); }}, {300000, [] { CHECK(running()); }}, {312000, [] { CHECK(!running()); CHECK(value(kNotObeyed) == 0); }}});

  // A fan without end switches
  play({{0, [] { p.ends = false; }}, {11000, [] { CHECK(taken(go(-1))); }}, {200000, [] { CHECK(p.in[1]); CHECK(value(kAtEnd) == 0); }}});

  // Local belongs to the people there. The pause counts from their last run too
  play({{100, [] { p.remote = false; p.green[1] = true; }}, {12000, [] { p.green[1] = false; CHECK(p.in[1]); CHECK(value(kDirection) == -1); CHECK(value(kNotObeyed) == 0); CHECK(go(1).why == kNotOnRemote); p.redButton = true; }},
        {13000, [] { p.redButton = false; p.remote = true; }}, {18000, [] { CHECK(!running()); CHECK(go(1).why == kBeforeReversing); }}, {23500, [] { CHECK(taken(go(1))); }}});
  // Started and stopped there while the unit looks on: no fault
  play({{100, [] { p.remote = false; }}, {3000, [] { p.green[0] = true; }}, {3200, [] { p.green[0] = false; }}, {3400, [] { CHECK(p.in[0]); CHECK(value(kNotObeyed) == 0); }},
        {5000, [] { CHECK(p.in[0]); CHECK(value(kNotObeyed) == 0); p.redButton = true; }},
        {5500, [] { p.redButton = false; p.remote = true; }}, {17000, [] { CHECK(!running()); CHECK(value(kNotObeyed) == 0); CHECK(taken(go(1))); }}, {18000, [] { CHECK(p.in[0]); }}});

  // The 24 V wire to the contacts is loose for a while. That is not somebody who turned the selector
  play({{11000, [] { go(1); }}, {14000, [] { p.redButton = true; }}, {14300, [] { p.redButton = false; }}, {18000, [] { CHECK(go(1).why == kStoppedHere); p.wireOff = true; }},
        {21000, [] { p.wireOff = false; }}, {40000, [] { CHECK(go(1).why == kStoppedHere); CHECK(!running()); p.remote = false; }}, {42000, [] { p.remote = true; }}, {43000, [] { CHECK(taken(go(1))); }}, {44000, [] { CHECK(p.in[0]); }}});
  // It comes loose right after the red button, before the lock is set. The lock comes all the same
  for (uint32_t ms : {200, 500, 1000, 1900})
    for (int w : {1, -1})
      play({{11000, [w] { go(w); }}, {14000, [] { p.redButton = true; }}, {14000 + ms, [] { p.wireOff = true; }}, {19000, [] { p.wireOff = p.redButton = false; }},
            {40000, [w] { CHECK(go(w).why == kStoppedHere); CHECK(go(-w).why == kStoppedHere); CHECK(!running()); }}});
  // Loose while the motor runs on Local, and it stops meanwhile: the pause counts from when the unit sees again.
  // Without a clamp here: one that sees a current without any contact reports not_obeyed
  play({{100, [] { p.remote = false; }}, {3000, [] { p.green[1] = true; }}, {3200, [] { p.green[1] = false; }}, {5000, [] { CHECK(p.in[1]); p.wireOff = true; p.amps = 0; }},
        {25000, [] { p.redButton = true; }}, {25500, [] { p.redButton = false; p.remote = true; p.wireOff = false; }}, {27000, [] { CHECK(!running()); CHECK(go(1).why == kBeforeReversing); }}});
  // With no motor running: the unit can't know, so it doesn't say "off"
  play({{5000, [] { CHECK(value(kRunning) == 0); p.wireOff = true; }}, {9000, [] { CHECK(value(kRunning) == -999); CHECK(value(kDirection) == -999); CHECK(value(kMainsOn) == 1); p.wireOff = false; }}, {10000, [] { CHECK(value(kRunning) == 0); }}});
  // For a moment only, while the motor runs: it stops, stays off, and nobody is told of a fault
  for (uint32_t ms : {20, 30, 50, 100, 300, 1000})
   for (int lag : {20, 80})
    play({{0, [lag] { p.lag = lag; }}, {11000, [] { go(1); }}, {14000, [] { p.wireOff = true; }}, {14000 + ms, [] { p.wireOff = false; }}, {17000, [ms] { CHECK(ms < 40 || !running()); if (!running()) CHECK(value(kNotObeyed) == 0); CHECK(!control.permit() || running()); }}});

  // The expander stops answering: off, and a fault. It answers again: still off, and no false alarm
  for (uint32_t ms : {300, 5000})
    play({{11000, [] { go(1); }}, {14000, [] { expanderChip.broken = true; }}, {14290, [] { CHECK(value(kSensorFault) == 1); CHECK(!control.permit()); }}, {14000 + ms, [] { expanderChip.broken = false; }},
          {30000, [] { CHECK(!running()); CHECK(value(kSensorFault) == 0); CHECK(value(kNotObeyed) == 0); CHECK(taken(go(1))); }}, {31000, [] { CHECK(p.in[0]); }}});

  // The end switch's contact in the coil circuit sticks: the other contact tells the unit, and the unit stops it
  play({{100, [] { p.coilContactStuck = true; p.place = 95; }}, {11000, [] { go(1); }}, {18000, [] { CHECK(!running()); CHECK(p.place < 102); CHECK(value(kAtEnd) == 1); }}});

  // The unit starts anew while a contactor is still in: no false alarm, and no order
  p.in[0] = true;
  p.charge = 0.9;
  play({{5000, [] { CHECK(!running()); CHECK(value(kNotObeyed) == 0); CHECK(p.starts == 0); }}});

  // On Local both orders do nothing, even with both start relays stuck
  play({{100, [] { p.remote = false; p.startStuck[0] = p.startStuck[1] = true; }}, {12000, [] { CHECK(go(1).why == kNotOnRemote); }}, {13000, [] { CHECK(!running()); }}});

  // The radio keeps the bus busy most of the time: nothing changes for the motor
  play({{0, [] { p.radioBusy = true; }}, {11000, [] { go(-1); }}, {13000, [] { CHECK(p.in[1]); }}, {30000, [] { CHECK(p.in[1]); ask(kStop); }}, {31000, [] { CHECK(!running()); }}});

  // A clamp that is not plugged in is a fault, and doesn't stop the motor
  play({{0, [] { p.clampOff = true; }}, {11000, [] { go(1); }}, {30000, [] { CHECK(p.in[0]); CHECK(value(kSensorFault) == 1); CHECK(value(kCurrent) == -999); }}});

  // The radio part stands still while the motor runs: no stop order would be heard, so the motor stops
  play({{11000, [] { CHECK(taken(go(1))); }}, {16000, [] { CHECK(control.permit()); radioPartStuck = true; }}, {61000, [] { CHECK(control.permit()); }},
        {78000, [] { CHECK(!control.permit()); radioPartStuck = false; p = Panel(); }}, {79000, [] {}}});

  // A weak battery matters only without the 24 V
  fakePower.USBREGSTATUS = 0;
  CHECK(!supplied());
  fakePower.USBREGSTATUS = 1;
  CHECK(supplied());

  printf("%d checks of the sketch, %d failed\n", done, bad);
  return bad != 0;
}
