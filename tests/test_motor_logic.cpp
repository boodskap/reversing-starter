#include "motor_logic.h"
#include <cstdio>
#include <initializer_list>
using namespace motor;
static int bad = 0, done = 0;
#define CHECK(x) (++done, (x) ? 0 : (++bad, printf("FAILED line %d: %s\n", __LINE__, #x)))

// A pretend starter with a seal-in contact, stepped every 50 ms
struct Rig {
  Control c; Inputs in; uint64_t t = 1000; bool welded = false, dead = false, linked = true; int pulses = 0; bool was = false; uint32_t load = 0;
  Rig() { in.remote = in.supplyOk = in.power = true; c.begin(t); }
  void run(uint64_t ms) {
    for (uint64_t end = t + ms; t < end; t += 50) {
      if (linked) c.heard(t);
      bool p = c.startPulse(t);
      if (p && !was) ++pulses;
      was = p;
      if (in.remote) {
        if (p && c.permit() && !dead) in.contact = true;
        if (!c.permit() && !welded) in.contact = false;
      }
      if (load) in.currentMa = in.contact ? load : 0;
      c.step(in, t);
      CHECK(!c.startPulse(t) || c.permit());
    }
  }
  bool start() { return c.order(true, in, t); }
  void stop() { c.order(false, in, t); }
  void ready() { run(61000); }
  void turn() { in.remote = false; run(1100); in.remote = true; run(100); }  // the selector, away and back
};

int main() {
  { Rig r; CHECK(!r.c.permit()); CHECK(!r.start()); CHECK(r.c.refused() == Reason::kResting);
    r.ready(); CHECK(!r.c.permit()); CHECK(r.start()); r.run(3000);
    CHECK(r.c.state() == State::kRunning); CHECK(r.pulses == 1); CHECK(r.c.starts24h(r.t) == 1);
    CHECK(r.start()); r.run(1000); CHECK(r.pulses == 1);
    r.stop(); CHECK(!r.c.permit()); r.run(200); CHECK(r.c.state() == State::kOff); CHECK(!r.c.notObeyed());
    CHECK(!r.start()); r.ready(); CHECK(r.start()); }
  { Rig r; r.ready(); r.in.remote = false; CHECK(!r.start()); CHECK(r.c.refused() == Reason::kNotRemote);
    r.in.remote = true; r.in.tripped = true; CHECK(!r.start()); CHECK(r.c.refused() == Reason::kTripped);
    r.in.tripped = false; r.in.supplyOk = false; CHECK(!r.start()); CHECK(r.c.refused() == Reason::kSupply); }
  // Starter does not pull in
  { Rig r; r.dead = true; r.ready(); r.start(); r.run(6000); CHECK(!r.c.permit()); CHECK(r.c.notObeyed());
    CHECK(r.c.stoppedBecause() == Reason::kNoProof); r.run(100000); CHECK(!r.c.permit());
    // The red button may have been held: somebody has to go there
    r.dead = false; CHECK(!r.start()); CHECK(r.c.refused() == Reason::kResetThere); r.turn(); CHECK(r.start()); r.run(2000); CHECK(!r.c.notObeyed()); }
  // The permit relay is stuck, and somebody presses the red button. The page must not start it again
  { Rig r; r.ready(); r.start(); r.run(2000); r.welded = true; r.stop(); r.run(6000); CHECK(r.c.notObeyed());
    r.in.contact = false; r.run(100); r.ready(); CHECK(r.c.notObeyed()); CHECK(!r.start()); CHECK(r.c.refused() == Reason::kResetThere);
    r.in.power = r.in.remote = false; r.run(5000); r.in.power = r.in.remote = true; r.run(100); CHECK(!r.start()); CHECK(r.c.notObeyed());
    r.welded = false; r.turn(); CHECK(!r.c.notObeyed()); CHECK(r.start()); }
  // The same, but pressed before the unit has noticed that the motor doesn't stop
  { Rig r; r.ready(); r.start(); r.run(2000); r.welded = true; r.stop(); r.run(3000); CHECK(!r.c.notObeyed());
    r.in.contact = false; r.ready(); CHECK(!r.start()); CHECK(r.c.refused() == Reason::kResetThere); r.turn(); CHECK(r.start()); }
  // A power cut just after the page's stop asks for no visit
  { Rig r; r.ready(); r.start(); r.run(2000); r.welded = true; r.stop(); r.run(3000); r.in.contact = false; r.run(500);
    r.in.power = r.in.remote = r.in.supplyOk = false; r.run(60000); r.in.power = r.in.remote = r.in.supplyOk = true; r.welded = false;
    r.ready(); CHECK(!r.c.waitsForReset()); CHECK(r.start()); }
  // A healthy starter that lets go within the time doesn't lock
  { Rig r; r.ready(); r.start(); r.run(2000); r.welded = true; r.stop(); r.run(1500); r.welded = false; r.ready(); CHECK(r.start()); }
  // Without the reset at the motor, all of this clears by itself
  { Rig r; r.c.settings.resetThere = false; r.ready(); r.start(); r.run(2000); r.welded = true; r.stop(); r.run(6000); CHECK(r.c.notObeyed());
    r.welded = false; r.run(200); CHECK(!r.c.notObeyed()); r.ready(); CHECK(r.start()); }
  // Stuck contactor: alarm, and no new start
  { Rig r; r.ready(); r.start(); r.run(2000); r.welded = true; r.stop(); r.run(4000); CHECK(!r.c.notObeyed());
    r.run(2000); CHECK(r.c.notObeyed()); r.run(100000); CHECK(!r.start()); CHECK(r.c.refused() == Reason::kStillRunning);
    r.welded = false; r.run(200); CHECK(r.c.notObeyed()); r.turn(); CHECK(!r.c.notObeyed()); }
  // Each of these stops a running motor and it stays off when the cause is gone
  for (int k = 0; k < 4; ++k) { Rig r; r.ready(); r.start(); r.run(2000);
    if (k == 0) r.in.tripped = true;
      if (k == 1) r.in.supplyOk = false;
      if (k == 2) r.in.remote = false;
      if (k == 3) r.in.contact = false;
    r.run(100); CHECK(!r.c.permit()); Reason w[] = {Reason::kTripped, Reason::kSupply, Reason::kNotRemote, Reason::kStoppedThere};
    CHECK(r.c.stoppedBecause() == w[k]); r.in.tripped = false; r.in.supplyOk = r.in.remote = true; r.run(300000); CHECK(!r.c.permit()); }
  // After the red button or a trip somebody has to turn the selector at the motor
  for (int k = 0; k < 2; ++k) { Rig r; r.ready(); r.start(); r.run(2000);
    (k ? r.in.tripped : r.in.contact) = k; r.run(100); r.in.tripped = false; r.ready(); CHECK(r.c.waitsForReset());
    CHECK(!r.start()); CHECK(r.c.refused() == Reason::kResetThere);
    r.in.power = r.in.remote = false; r.run(5000); r.in.power = r.in.remote = true; r.run(100); CHECK(r.c.waitsForReset());  // a power cut doesn't release it
    r.in.remote = false; r.run(500); r.in.remote = true; r.run(100); CHECK(!r.start());
    r.in.remote = false; r.run(1100); r.in.remote = true; r.run(100); CHECK(!r.c.waitsForReset()); CHECK(r.start()); }
  // A power cut stops the motor and asks for no visit. The overload's relay may drop a moment earlier
  { Rig r; r.ready(); r.start(); r.run(2000); r.in.contact = false; r.in.tripped = true; r.run(500);
    r.in.power = r.in.remote = r.in.supplyOk = false; r.run(60000); r.in.power = r.in.remote = r.in.supplyOk = true; r.in.tripped = false;
    r.ready(); CHECK(!r.c.permit()); CHECK(!r.c.waitsForReset()); CHECK(r.start()); }
  // The contact says off, but the motor takes current
  for (int k = 0; k < 2; ++k) { Rig r; r.ready(); r.start(); r.run(2000); r.stop(); r.run(100); r.in.remote = !k;
    r.in.currentKnown = true; r.in.currentMa = 9000; r.run(2000); CHECK(!r.c.running());
    r.run(7000); CHECK(r.c.running()); CHECK(r.c.notObeyed()); r.in.remote = true; r.ready(); CHECK(!r.start()); CHECK(r.c.refused() == Reason::kStillRunning);
    r.in.currentMa = 200; r.run(100); CHECK(!r.c.running()); CHECK(r.c.notObeyed()); r.turn(); CHECK(!r.c.notObeyed()); CHECK(r.start()); }
  // One pole sticks and the contact opens: at no moment does it say that the motor is off
  { Rig r; r.in.currentKnown = true; r.ready(); r.start(); r.in.currentMa = 9000; r.run(2000); r.stop();
    for (int i = 0; i < 200; ++i) { r.run(50); CHECK(r.c.running()); }
    CHECK(r.c.notObeyed()); r.in.currentMa = 0; r.run(100); CHECK(!r.c.running()); }
  // A current that is measured a little late is no fault
  { Rig r; r.in.currentKnown = true; r.ready(); r.start(); r.in.currentMa = 9000; r.run(2000); r.stop(); r.run(400); CHECK(r.c.running());
    r.in.currentMa = 0; r.run(100); CHECK(!r.c.running()); r.run(10000); CHECK(!r.c.notObeyed()); CHECK(!r.c.waitsForReset()); }
  // A 24 V wire in the panel comes loose: every contact reads open, or every one but a bridge at the unit's
  // terminal V. Nobody has turned the selector, so the lock stays, also when it makes contact again
  for (int bridge = 0; bridge < 2; ++bridge)
    for (int ms : {900, 1100, 5000, 600000}) { Rig r; r.ready(); r.start(); r.run(2000); r.in.contact = false; r.ready(); CHECK(r.c.waitsForReset());
      for (int n = 0; n < 3; ++n) {
        r.in.remote = false; r.in.tripped = true; r.in.supplyOk = bridge; r.run(ms);
        r.in.remote = r.in.supplyOk = true; r.in.tripped = false; r.run(500); }
      CHECK(r.c.waitsForReset()); CHECK(!r.start()); CHECK(r.c.refused() == Reason::kResetThere); r.turn(); CHECK(r.start()); }
  // The selector releases it on Local with the motor running too, and after a trip once the relay is reset
  { Rig r; r.ready(); r.start(); r.run(2000); r.in.contact = false; r.ready(); r.in.remote = false; r.in.contact = true; r.run(1100);
    CHECK(!r.c.waitsForReset()); r.in.contact = false; r.run(100); r.in.remote = true; r.ready(); CHECK(r.start()); }
  { Rig r; r.ready(); r.start(); r.run(2000); r.in.tripped = true; r.run(3000); CHECK(r.c.waitsForReset());
    r.in.remote = false; r.run(5000); CHECK(r.c.waitsForReset()); r.in.tripped = false; r.run(1100); CHECK(!r.c.waitsForReset()); r.in.remote = true; r.ready(); CHECK(r.start()); }
  // The unit restarts while the contactor is still in, and counts from 0: no false alarm. If it stays in, there is one
  for (int stays = 0; stays < 2; ++stays) { Rig r; r.t = 0; r.c.begin(0); r.in.currentKnown = true; r.in.currentMa = 9000; r.in.contact = r.welded = true;
    r.run(1000); CHECK(!r.c.notObeyed()); CHECK(!r.c.waitsForReset()); r.welded = stays; if (!stays) r.in.currentMa = 0; r.run(10000);
    CHECK(r.c.notObeyed() == (stays != 0)); CHECK(r.c.waitsForReset() == (stays != 0)); }
  // Radio lost
  { Rig r; r.ready(); r.start(); r.run(2000); r.linked = false; r.run(14 * 60000); CHECK(r.c.permit()); r.run(2 * 60000);
    CHECK(!r.c.permit()); CHECK(r.c.stoppedBecause() == Reason::kLinkLost); }
  { Rig r; r.c.settings.linkLossMin = 0; r.ready(); r.start(); r.linked = false; r.run(50 * 60000); CHECK(r.c.permit());
    r.run(11 * 60000); CHECK(!r.c.permit()); CHECK(r.c.stoppedBecause() == Reason::kLongestRun); }
  // Dry: not during the start, not for a short dip, but when it lasts
  { Rig r; r.c.settings.normalMa = 8000; r.in.currentKnown = true; r.load = 8000; r.ready(); r.start(); r.run(20000);
    r.load = 3000; r.run(8000); r.load = 8000; r.run(1000); CHECK(r.c.permit());
    r.load = 3000; r.run(11000); CHECK(!r.c.permit()); CHECK(r.c.dry()); r.run(100000); CHECK(!r.c.permit()); CHECK(r.c.dry());
    r.load = 8000; CHECK(r.start()); CHECK(!r.c.dry()); }
  // Starts are counted over 24 hours, local ones too
  { Rig r; r.c.settings.mostStarts = 2; r.c.settings.restS = 1; r.ready();
    r.in.remote = false; r.in.contact = true; r.run(3000); CHECK(!r.c.notObeyed()); r.in.contact = false; r.run(1000); r.in.remote = true; r.run(2000);
    CHECK(r.start()); r.run(2000); r.stop(); r.run(3000); CHECK(!r.start()); CHECK(r.c.refused() == Reason::kTooManyStarts);
    r.run(24ull * 3600000); CHECK(r.start()); }
  // A loose wire at M that blinks doesn't use them up, and a product can leave out the local ones
  { Rig r; r.c.settings.mostStarts = 2; r.ready(); r.in.remote = false;
    for (int k = 0; k < 20; ++k) { r.in.contact = true; r.run(1000); r.in.contact = false; r.run(500); }
    CHECK(r.c.starts24h(r.t) == 0); r.run(3000); r.in.contact = true; r.run(60000); CHECK(r.c.starts24h(r.t) == 1);
    for (int k = 0; k < 20; ++k) { r.in.contact = false; r.run(100); r.in.contact = true; r.run(5000); }
    CHECK(r.c.starts24h(r.t) == 1);
    r.in.contact = false; r.run(3000); r.c.settings.countOthers = false; r.in.contact = true; r.run(60000); CHECK(r.c.starts24h(r.t) == 1); }
  // The radio part of the program stands still
  { Rig r; r.ready(); r.start(); r.run(2000); r.c.deaf(r.t); CHECK(!r.c.permit()); CHECK(r.c.stoppedBecause() == Reason::kLinkLost); r.ready();
    r.c.deaf(r.t); CHECK(r.start()); CHECK(r.c.permit()); }
  printf("%d checks, %d failed\n", done, bad);
  return bad != 0;
}
