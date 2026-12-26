// Decides when a motor may run. It uses no Arduino code, so it can be tested on a computer.
//
// The unit has two outputs. On Remote, "Permit" has to be closed for the motor to run, and "Start"
// switches it on in a moment. How their relays are wired is in the wiring diagram and nowhere else:
// the start relay must not simply go across the green button.
//
// The rules: off after every start of the unit, one order for every start, and nothing that
// stopped the motor is undone by itself. Whether the motor runs is read from the starter's own
// contact, never taken from the order.
#pragma once
#include <stdint.h>

namespace motor {

enum class State : uint8_t { kOff, kStarting, kRunning, kStopping };

// Why an order to start was refused, or why the motor was last stopped. The numbers go over the
// radio: never change them.
enum class Reason : uint8_t {
  kNone = 0,
  kOrder = 1,          // stopped by an order
  kNotRemote = 2,      // the selector is not on Remote
  kTripped = 3,        // the overload relay has tripped
  kSupply = 4,         // phase lost, or phases in the wrong order
  kResting = 5,        // too soon after the last stop
  kTooManyStarts = 6,  // too many starts in 24 hours
  kStillRunning = 7,   // the starter's contact is closed although it should be open
  kNoProof = 8,        // the starter's contact did not close in time
  kStoppedThere = 9,   // stopped at the starter, by its red button or a loss of power
  kLinkLost = 10,      // no contact with the receiver for too long
  kLongestRun = 11,    // ran for the longest time allowed
  kDry = 12,           // current far below normal: the pump may be running dry
  kResetThere = 13,    // stopped at the motor or tripped, and not yet released there
};

struct Settings {
  uint32_t restS = 60;         // least rest between a stop and the next start
  uint32_t mostStarts = 50;    // in 24 hours
  uint32_t proofS = 5;         // time for the starter's contact to follow
  uint32_t linkLossMin = 15;   // 0 = keep running
  uint32_t longestRunMin = 60;
  uint32_t normalMa = 0;       // 0 = no protection against running dry
  uint32_t dryPercent = 60;
  uint32_t startPulseMs = 800;
  uint32_t releaseMs = 2000;   // a healthy starter lets go within this time after the permit
  uint32_t flowMa = 1000;      // more than this means that the motor has power, whatever the contact says
  bool resetThere = true;      // after the red button or a trip, only the selector at the motor allows a new start
  bool countOthers = true;     // starts at the starter itself count for mostStarts too
};

struct Inputs {
  bool remote = false;    // selector on Remote
  bool contact = false;   // the starter's auxiliary contact is closed
  bool tripped = false;   // overload relay
  bool supplyOk = false;  // phase-failure relay, or a bridge where there is none
  bool power = false;     // the 24 V are there and the inputs can be read
  bool currentKnown = false;
  uint32_t currentMa = 0;
};

class Control {
 public:
  Settings settings;

  // `now` is in milliseconds and must not wrap round, so it has 64 bits.
  void begin(uint64_t now) {
    // How long the motor has rested is not known after a restart, so the rest starts again.
    stoppedAt_ = heardAt_ = now;
  }

  bool permit() const { return state_ == State::kStarting || state_ == State::kRunning; }
  bool startPulse(uint64_t now) const {
    return state_ == State::kStarting && now - since_ >= kPermitFirstMs &&
           now - since_ < kPermitFirstMs + settings.startPulseMs;
  }

  State state() const { return state_; }
  Reason refused() const { return refused_; }          // of the last order to start
  Reason stoppedBecause() const { return stopped_; }
  bool dry() const { return dry_; }
  // Stopped at the motor, tripped or not obeyed. Turning the selector away from Remote and back releases
  // it, while the overload relay and the supply are good.
  bool waitsForReset() const { return locked_; }
  // By the contact, or by the current if that says otherwise
  bool running() const { return contact_ || flows_ || runsOn_; }
  // Did not start or stop as ordered, or runs although it may not. An electrician has to look. Once
  // it would not stop, this stays until somebody has turned the selector.
  bool notObeyed() const { return failedStart_ || wontStop_ || keptOn_; }
  uint32_t starts24h(uint64_t now) {
    age(now);
    uint32_t sum = 0;
    for (uint16_t n : perHour_) sum += n;
    return sum;
  }

  uint32_t restLeftS(uint64_t now) const {
    const uint64_t rested = now - stoppedAt_, wanted = uint64_t(settings.restS) * 1000;
    return rested < wanted ? uint32_t((wanted - rested + 999) / 1000) : 0;
  }
  // Of the run that goes on, or of the last one
  uint32_t runMinutes(uint64_t now) const { return uint32_t((contact_ ? now - ranFrom_ : lastRun_) / 60000); }

  // The receiver or the network was heard.
  void heard(uint64_t now) { heardAt_ = now; }
  // The program's radio part stands still, so no order to stop could come through.
  void deaf(uint64_t now) {
    if (permit()) stop(Reason::kLinkLost, now);
  }

  // Returns whether the order is obeyed. A stop always is.
  bool order(bool run, const Inputs& in, uint64_t now) {
    heard(now);
    if (!run) {
      if (permit()) stop(Reason::kOrder, now);
      return true;
    }
    if (permit()) return true;
    refused_ = whyNot(in, now);
    if (refused_ != Reason::kNone) return false;
    dry_ = failedStart_ = false;
    lowSince_ = kNever;
    count(now);
    enter(State::kStarting, now);
    return true;
  }

  // Call this often, at least every 50 ms.
  void step(const Inputs& in, uint64_t now) {
    if (in.contact != contact_) {
      contact_ = in.contact;
      // Started at the starter itself, with the selector on Local. A loose wire that blinks is no start
      const bool others = contact_ && !permit() && settings.countOthers && now - stoppedAt_ >= kStartMs;
      othersFrom_ = others ? now : kNever;
      if (contact_) {
        ranFrom_ = now;
      } else {
        stoppedAt_ = now;
        lastRun_ = now - ranFrom_;
        // Off only counts once the current is gone too: one pole of the contactor may be stuck
        runsOn_ = overFlow(in);
      }
    }
    if (othersFrom_ != kNever && now - othersFrom_ >= kStartMs) {
      othersFrom_ = kNever;
      count(now);
    }

    if (in.contact || !overFlow(in)) runsOn_ = false;
    watchCurrent(in, now);
    watchReset(in, now);

    switch (state_) {
      case State::kStarting:
        if (mustStop(in, now)) break;
        if (contact_) {
          enter(State::kRunning, now);
        } else if (now - since_ >= proofMs()) {
          failedStart_ = true;
          stop(Reason::kNoProof, now);
          // Perhaps somebody holds the red button or has locked the emergency stop
          lock();
        }
        break;
      case State::kRunning:
        if (mustStop(in, now)) break;
        if (!contact_) {
          stop(Reason::kStoppedThere, now);
          hold(now);
        } else if (now - since_ >= uint64_t(settings.longestRunMin) * 60000) stop(Reason::kLongestRun, now);
        else if (runsDry(in, now)) {
          dry_ = true;
          stop(Reason::kDry, now);
        }
        break;
      case State::kStopping:
        if (!contact_) {
          // It let go so late that somebody at the motor may have done it, with the permit relay stuck
          if (now - since_ > settings.releaseMs) hold(now);
          enter(State::kOff, now);
        }
        break;
      case State::kOff:
        break;
    }

    // With the selector on Local the motor may run without us. On Remote, a closed contact while
    // the permit is open means a stuck contactor or a bridged permit. Current without a closed
    // contact is wrong on both: one pole is stuck, or the contact's wire is broken.
    if (permit() || !(flows_ || (contact_ && in.remote))) {
      wontStop_ = false;
      wrongSince_ = kNever;
    } else {
      if (wrongSince_ == kNever) wrongSince_ = now;
      if (now - wrongSince_ >= proofMs()) wontStop_ = true;
    }
    // When it stops after all, it was somebody at the motor, and the permit relay may be stuck
    if (wontStop_) {
      keptOn_ = settings.resetThere;
      lock();
    }
  }

 private:
  static constexpr uint64_t kNever = UINT64_MAX;   // not 0: that is the moment of the unit's start
  static constexpr uint64_t kPermitFirstMs = 100;  // the permit closes before the start
  static constexpr uint64_t kHourMs = 3600000;
  static constexpr uint64_t kSettleMs = 10000;     // a pump's current settles after the start
  static constexpr uint64_t kDryMs = 10000;
  static constexpr uint64_t kFlowMs = 3000;
  static constexpr uint64_t kHoldMs = 2000;        // a 24 V supply is empty well before this
  static constexpr uint64_t kAwayMs = 1000;
  static constexpr uint64_t kStartMs = 2000;       // a contact that opens or closes for less is not counted as a start

  uint64_t proofMs() const { return uint64_t(settings.proofS) * 1000; }

  Reason whyNot(const Inputs& in, uint64_t now) {
    if (!in.remote) return Reason::kNotRemote;
    if (in.tripped) return Reason::kTripped;
    if (!in.supplyOk) return Reason::kSupply;
    if (running() || in.contact || state_ == State::kStopping) return Reason::kStillRunning;
    if (locked_ || holding_) return Reason::kResetThere;
    if (now - stoppedAt_ < uint64_t(settings.restS) * 1000) return Reason::kResting;
    if (starts24h(now) >= settings.mostStarts) return Reason::kTooManyStarts;
    return Reason::kNone;
  }

  bool mustStop(const Inputs& in, uint64_t now) {
    Reason why = Reason::kNone;
    if (!in.remote) why = Reason::kNotRemote;
    else if (in.tripped) why = Reason::kTripped;
    else if (!in.supplyOk) why = Reason::kSupply;
    else if (settings.linkLossMin && now - heardAt_ >= uint64_t(settings.linkLossMin) * 60000)
      why = Reason::kLinkLost;
    if (why == Reason::kNone) return false;
    stop(why, now);
    return true;
  }

  bool overFlow(const Inputs& in) const { return in.currentKnown && in.currentMa > settings.flowMa; }

  void watchCurrent(const Inputs& in, uint64_t now) {
    if (in.contact || !overFlow(in)) {
      flowFrom_ = kNever;
      flows_ = false;
    } else if (flowFrom_ == kNever) {
      flowFrom_ = now;
    } else if (now - flowFrom_ >= kFlowMs) {
      flows_ = true;
    }
  }

  // Somebody pressed the red button, or the overload relay tripped. A power cut looks the same at
  // first, but takes the unit's own supply away too, so it is only believed after a while.
  void hold(uint64_t now) {
    if (settings.resetThere && !locked_ && !holding_) {
      holding_ = true;
      holdFrom_ = now;
    }
  }
  void lock() { locked_ = settings.resetThere; }
  void watchReset(const Inputs& in, uint64_t now) {
    if (in.power && in.remote && in.tripped) hold(now);
    if (holding_) {
      if (!in.power) {
        holding_ = false;
      } else if (now - holdFrom_ >= kHoldMs) {
        holding_ = false;
        locked_ = true;
      }
    }
    // With a loose 24 V wire in the panel every contact reads open, the selector's too. That is nobody who
    // turned it. So it only counts while the contacts that are closed in good times read closed.
    if (!locked_ || !in.power || in.remote || in.tripped || !in.supplyOk) {
      awayFrom_ = kNever;
    } else if (awayFrom_ == kNever) {
      awayFrom_ = now;
    } else if (now - awayFrom_ >= kAwayMs) {
      locked_ = keptOn_ = false;
    }
  }

  bool runsDry(const Inputs& in, uint64_t now) {
    bool low = settings.normalMa && in.currentKnown && now - since_ >= kSettleMs &&
               uint64_t(in.currentMa) * 100 < uint64_t(settings.normalMa) * settings.dryPercent;
    if (!low) {
      lowSince_ = kNever;
      return false;
    }
    if (lowSince_ == kNever) lowSince_ = now;
    return now - lowSince_ >= kDryMs;
  }

  void stop(Reason why, uint64_t now) {
    stopped_ = why;
    // A start that failed counts as a stop too: the motor may have been under current.
    stoppedAt_ = now;
    enter(State::kStopping, now);
  }

  void enter(State s, uint64_t now) {
    state_ = s;
    since_ = now;
  }

  void age(uint64_t now) {
    uint64_t hour = now / kHourMs;
    if (hour - hour_ >= 24) {
      for (uint16_t& n : perHour_) n = 0;
    } else {
      for (uint64_t h = hour_ + 1; h <= hour; ++h) perHour_[h % 24] = 0;
    }
    hour_ = hour;
  }
  void count(uint64_t now) {
    age(now);
    ++perHour_[hour_ % 24];
  }

  State state_ = State::kOff;
  Reason refused_ = Reason::kNone, stopped_ = Reason::kNone;
  bool flows_ = false, runsOn_ = false, holding_ = false, locked_ = false, keptOn_ = false;
  uint64_t flowFrom_ = kNever, holdFrom_ = 0, awayFrom_ = kNever;
  bool contact_ = false, dry_ = false, failedStart_ = false, wontStop_ = false;
  uint64_t since_ = 0, stoppedAt_ = 0, heardAt_ = 0, lowSince_ = kNever, wrongSince_ = kNever;
  uint64_t ranFrom_ = 0, lastRun_ = 0, othersFrom_ = kNever;
  uint64_t hour_ = 0;
  uint16_t perHour_[24] = {};
};

}  // namespace motor
