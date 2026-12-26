// Runs a three-phase motor forward and backward through a reversing starter with two contactors, by
// order of the home receiver.
// Board: Seeed XIAO nRF52840 with a Wio-SX1262 radio, on the motor control unit's circuit board,
// with the direction board on its extension pins.
//
// Three bought relays in the starter panel do the switching:
//   PERMIT          has to be on for the motor to run on Remote. It holds only while this program runs
//                   and allows the motor to run.
//   START FORWARD,  one of them is on for a moment to switch the motor on.
//   START BACKWARD
// Wire them only as in docs/wiring_diagram.pdf. The start relays have a path of their own, and must never
// go straight across the green buttons: a stuck relay could then start the motor on Local. The interlock
// between the contactors and the end switches are wired in the panel, and work without this program.
//
// The rules are in motor_logic.h and reversing.h, the connections in panel.h and direction_board.h.
// Radio, settings and set-up over USB are the same in all products: sensor_node.h and order_node.h.
#include "order_node.h"

#include "direction_board.h"
#include "motor_logic.h"
#include "panel.h"
#include "reversing.h"

// Used by both the motor task and the radio code, always inside a critical section
motor::Reversing drive;
motor::Control& control = drive.control;  // the part that is the same in all motor units
motor::Inputs inputs;
motor::WayInputs ways;
bool contactsLost = true;   // no good answer from the port expander or the direction board
bool clampKnown = false, clampWrong = false;
uint32_t milliamps = 0;
uint64_t motorNow = 0;      // milliseconds since the start, never wraps
volatile uint32_t beats = 0;  // counts up while the motor task runs

struct Lock {
  Lock() { taskENTER_CRITICAL(); }
  ~Lock() { taskEXIT_CRITICAL(); }
};

// The converter's 5 V, or a USB cable
bool mainsOn() { return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk; }

// The radio part of the program tells that it still runs. Without it no order to stop would be heard.
volatile uint32_t loopAt = 0;
constexpr int32_t MOST_SILENT_S = 60;
void radioPartRuns() { loopAt = xTaskGetTickCount(); }

// sensor_node.h asks: a weak battery must not make the unit report seldom or stop listening while the 24 V is there
bool supplied() { return mainsOn(); }

// ---------- The motor task ----------

void motorTask(void*) {
  static panel::Expander expander;
  static panel::DirectionBoard board;
  static panel::Clamp clamp;
  panel::Contacts seen, before;
  panel::WayContacts seenWays, beforeWays;
  uint64_t closedAt = 0;  // when the overload's relay was last seen closed
  uint32_t lastTick = xTaskGetTickCount(), goodAt = lastTick;
  uint64_t ticks = 0;
  bool level = false, lost = true;
  for (uint32_t turn = 0;; turn++) {
    vTaskDelay(1);  // one tick is just under a millisecond
    const uint32_t tick = xTaskGetTickCount();
    ticks += static_cast<uint32_t>(tick - lastTick);
    lastTick = tick;
    const uint64_t now = ticks * 1000 / configTICK_RATE_HZ;

    // The permit relay holds only while this pin keeps changing. If the program hangs, it lets go.
    level = control.permit() && !level;
    digitalWrite(panel::PIN_PERMIT, level ? HIGH : LOW);
    clamp.sample();

    if (turn % 10) continue;
    panel::Contacts fresh;
    panel::WayContacts freshWays;
    if (expander.exchange(drive.startForward(now), control.permit(), fresh) && fresh.known &&
        board.exchange(drive.startBackward(now), freshWays) && freshWays.known) {
      goodAt = tick;
      if (lost) {  // back again: what it finds now counts from here
        seen = before = fresh;
        seenWays = beforeWays = freshWays;
      }
      // A contact bounces, so two readings in a row have to agree
      if (fresh.remote == before.remote) seen.remote = fresh.remote;
      if (fresh.runs == before.runs) seen.runs = fresh.runs;
      if (fresh.healthy == before.healthy) seen.healthy = fresh.healthy;
      if (fresh.supply == before.supply) seen.supply = fresh.supply;
      if (freshWays.backwardIn == beforeWays.backwardIn) seenWays.backwardIn = freshWays.backwardIn;
      if (freshWays.forwardClear == beforeWays.forwardClear) seenWays.forwardClear = freshWays.forwardClear;
      if (freshWays.backwardClear == beforeWays.backwardClear) seenWays.backwardClear = freshWays.backwardClear;
      before = fresh;
      beforeWays = freshWays;
      lost = false;
    } else if (tick - goodAt > configTICK_RATE_HZ / 4) {
      // Without its inputs the unit knows nothing, so nothing is allowed
      seen = before = panel::Contacts();
      seenWays = beforeWays = panel::WayContacts();
      lost = true;
    }

    Lock lock;
    motorNow = now;
    contactsLost = lost;
    inputs.remote = seen.remote;
    ways.forwardIn = seen.runs;
    ways.backwardIn = seenWays.backwardIn;
    ways.forwardEnd = !seenWays.forwardClear;
    ways.backwardEnd = !seenWays.backwardClear;
    // The phase relay sits in front of the overload relay in the control circuit. While it is open, the
    // overload's relay K3 has no voltage and says nothing. The two let go in any order.
    if (seen.healthy || !seen.supply) closedAt = now;
    inputs.tripped = lost || now - closedAt >= OPEN_MS;
    inputs.supplyOk = seen.supply;
    inputs.power = !lost && mainsOn();
    clampKnown = clamp.plausible();
    clampWrong = clamp.ready() && !clamp.plausible();
    milliamps = clamp.milliamps();
    inputs.currentKnown = clampKnown;
    inputs.currentMa = milliamps;
    // The other task may have told after `tick` was read, so the difference can be below 0
    if (static_cast<int32_t>(tick - loopAt) > static_cast<int32_t>(MOST_SILENT_S * configTICK_RATE_HZ)) control.deaf(now);
    drive.step(inputs, ways, now);
    beats++;
  }
}

// ---------- What the shared code asks for ----------

void takeMotorSettings() {
  motor::Settings s;
  s.restS = setting(sensorlink::kRestS);
  s.mostStarts = setting(sensorlink::kMostStarts);
  s.linkLossMin = setting(sensorlink::kLinkLossMin);
  s.proofS = setting(sensorlink::kProofS);
  s.longestRunMin = setting(sensorlink::kMaxRunMin);
  s.flowMa = uint32_t(CLAMP_AMPS_PER_VOLT * 1000 / 30);
  s.resetThere = RESET_AT_MOTOR;
  motor::WaySettings w;
  w.pauseS = setting(sensorlink::kReversePauseS);
  w.jamMa = uint32_t(setting(sensorlink::kMotorMa)) * JAM_PERCENT / 100;
  w.leaveEndS = LEAVE_END_S;
  Lock lock;
  control.settings = s;
  drive.settings = w;
}

sensorlink::Why whyFor(motor::Reason r) {
  switch (r) {
    case motor::Reason::kNone: return sensorlink::kNoReason;
    case motor::Reason::kNotRemote: return sensorlink::kNotOnRemote;
    case motor::Reason::kTripped: return sensorlink::kIsTripped;
    case motor::Reason::kSupply: return sensorlink::kNoSupply;
    case motor::Reason::kResting: return sensorlink::kResting;
    case motor::Reason::kTooManyStarts: return sensorlink::kTooManyStarts;
    case motor::Reason::kStillRunning: return sensorlink::kStillStopping;
    case motor::Reason::kResetThere: return sensorlink::kStoppedHere;
    default: return sensorlink::kUnitFault;
  }
}

sensorlink::Why whyFor(motor::WayNo no) {
  switch (no) {
    case motor::WayNo::kNothing: return sensorlink::kNoReason;
    case motor::WayNo::kTurning: return sensorlink::kBeforeReversing;
    case motor::WayNo::kAtEnd: return sensorlink::kLimitReached;
    case motor::WayNo::kBothEnds: return sensorlink::kUnitFault;
    case motor::WayNo::kResetThere: return sensorlink::kStoppedHere;
    case motor::WayNo::kAskControl: return whyFor(control.refused());
  }
  return sensorlink::kUnitFault;
}

uint8_t lastWhy = sensorlink::kNoReason;

void obeyOrder(const sensorlink::UnitOrder& order, sensorlink::UnitReply& reply) {
  Lock lock;
  if (order.action != sensorlink::kStart) {
    drive.stop(inputs, motorNow);
  } else {
    // A start has to say which way. One that doesn't, from a wireless button for example, is refused
    const int32_t asked = order.with.get(sensorlink::kDirectionSet, 0);
    if (asked != 1 && asked != -1) {
      reply.why = lastWhy = sensorlink::kCannotDoThat;
      return;  // kOrderRefused is filled in already
    }
    const motor::Way way = asked > 0 ? motor::Way::kForward : motor::Way::kBackward;
    if (contactsLost) {
      reply.why = lastWhy = sensorlink::kUnitFault;
      return;
    }
    if (drive.wanted() == way) {
      reply.why = sensorlink::kAlreadyRunning;
      return;
    }
    const motor::WayNo no = drive.start(way, inputs, motorNow);
    if (no != motor::WayNo::kNothing) {
      reply.why = lastWhy = whyFor(no);
      reply.waitS = drive.waitS(way, motorNow);
      return;
    }
    lastWhy = sensorlink::kNoReason;
  }
  reply.result = sensorlink::kOrderTaken;
  reply.why = sensorlink::kNoReason;
}

uint8_t unitState() {
  Lock lock;
  return (control.running() ? sensorlink::kStateRunning : 0) | (inputs.remote ? sensorlink::kStateRemote : 0) |
         (!contactsLost && inputs.remote && inputs.tripped ? sensorlink::kStateTripped : 0);
}

bool clampWanted() { return drive.settings.jamMa > 0; }

// What the receiver should hear about at once
uint32_t picture() {
  Lock lock;
  return control.running() | inputs.remote << 1 | inputs.tripped << 2 | inputs.supplyOk << 3 |
         drive.notObeyed() << 4 | drive.jammed() << 5 | contactsLost << 6 |
         drive.waitsForReset() << 7 | ways.forwardEnd << 8 | ways.backwardEnd << 9 |
         uint32_t(static_cast<int>(drive.runs()) + 1) << 10 | (clampWanted() && clampWrong) << 12;
}
uint32_t told = 0;
bool toldMains = false;

// The motor task has to count up. If it stands still, the permit has dropped already: start again.
void lookAfterMotorTask() {
  static uint32_t lastBeats = 0, changedAt = millis();
  if (beats != lastBeats) {
    lastBeats = beats;
    changedAt = millis();
  } else if (millis() - changedAt > 3000) {
    NVIC_SystemReset();
  }
}

void measure(sensorlink::Report& report, float) {
  radioPartRuns();
  takeMotorSettings();
  told = picture();
  toldMains = mainsOn();
  Lock lock;
  auto& v = report.values;
  const bool known = !contactsLost;
  const bool sees = inputs.remote || ways.forwardIn || ways.backwardIn || !ways.forwardEnd || !ways.backwardEnd || inputs.supplyOk;
  if (known) {
    // Without its 24 V the unit sees every contact as open, and with the contacts' own 24 V wire off too. On
    // Local the motor may run all the same, so then nothing is said about it.
    if ((toldMains && sees) || control.running()) v.add(sensorlink::kRunning, control.running());
    if (toldMains) v.add(sensorlink::kRemoteAllowed, inputs.remote);
    // Without its 24 V the contacts say nothing about the motor's protection
    v.add(sensorlink::kTripped, toldMains && inputs.tripped);
    v.add(sensorlink::kSupplyFault, toldMains && !inputs.supplyOk);
  }
  v.add(sensorlink::kNotObeyed, drive.notObeyed());
  v.add(sensorlink::kJammed, drive.jammed());
  // Both ends at once can't be: a wire is broken, or a switch is stuck, or the control voltage is gone
  const bool bothEnds = ways.forwardEnd && ways.backwardEnd;
  v.add(sensorlink::kSensorFault, !known || (toldMains && inputs.supplyOk && bothEnds) || (clampWanted() && clampWrong));
  v.add(sensorlink::kMainsOn, toldMains);
  if (known && toldMains) {
    if (sees) v.add(sensorlink::kDirection, static_cast<int>(drive.runs()));
    if (!bothEnds) v.add(sensorlink::kAtEnd, ways.forwardEnd - ways.backwardEnd);
  }
  // A report holds twelve readings, so the run time and the number of starts are left out here
  if (clampKnown) v.add(sensorlink::kCurrent, milliamps);
  v.add(sensorlink::kRefusedWhy, drive.waitsForReset() ? uint8_t(sensorlink::kStoppedHere) : lastWhy);
}

bool reportNow() {
  radioPartRuns();
  lookAfterMotorTask();
  return picture() != told || mainsOn() != toldMains;
}

void reported(bool delivered) {
  // New settings came with the answer
  takeMotorSettings();
  if (!delivered) return;
  Lock lock;
  control.heard(motorNow);
}

void prepareSensor() {
  // First of all: no permit
  pinMode(panel::PIN_PERMIT, OUTPUT);
  digitalWrite(panel::PIN_PERMIT, LOW);
  pinMode(panel::PIN_EXPANDER, OUTPUT);
  digitalWrite(panel::PIN_EXPANDER, HIGH);
}

void setup() {
  beginNode();
  takeMotorSettings();
  drive.begin(0);
  radioPartRuns();
  xTaskCreate(motorTask, "motor", 512, nullptr, TASK_PRIO_HIGH, nullptr);
}

void loop() { runNode(); }
