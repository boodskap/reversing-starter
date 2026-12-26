// What is special about a motor that runs both ways: which way it may start, the pause before it
// turns, the end switches, and the faults that only two contactors can have. It stands in front of
// motor_logic.h, which decides everything else. No Arduino code, so it can be tested on a computer.
//
// The interlock between the two contactors and the stop at an end are wired in the panel and work
// without this program. What is here comes on top.
#pragma once
#include "motor_logic.h"

namespace motor {

enum class Way : int8_t { kBackward = -1, kNone = 0, kForward = 1 };

struct WaySettings {
  uint32_t pauseS = 10;     // from standing still to a start the other way
  uint32_t jamMa = 0;       // more than this for a second means that it is stuck. 0 = not watched
  uint32_t leaveEndS = 8;   // it must have left the end it came from within this time. 0 = not watched
};

struct WayInputs {
  bool forwardIn = false, backwardIn = false;    // the two contactors' own contacts
  bool forwardEnd = false, backwardEnd = false;  // end switch reached, or its wire broken
};

// Why this part refused a start
enum class WayNo : uint8_t {
  kNothing = 0,
  kAskControl,  // control.refused() has the reason
  kTurning,     // it has to stand still for longer before it turns the other way
  kAtEnd,
  kBothEnds,    // both switches say "end": a wire is broken or a switch is stuck
  kResetThere,  // the selector at the motor has to be turned first
};

class Reversing {
 public:
  Control control;
  WaySettings settings;

  void begin(uint64_t now) {
    control.begin(now);
    // Which way it ran last is not known, so either way counts as turning round
    lastWay_ = Way::kNone;
    lastRan_ = now;
  }

  bool permit() const { return control.permit(); }
  // The start relay gets its pulse a while after the permit. A contactor that comes in before the
  // pulse means that a start relay is stuck: that is found out at each start.
  bool startForward(uint64_t now) const { return way_ == Way::kForward && pulse(now); }
  bool startBackward(uint64_t now) const { return way_ == Way::kBackward && pulse(now); }

  Way wanted() const { return permit() ? way_ : Way::kNone; }
  // The way it runs, by the contactors' contacts. kNone while it stands, or if both contacts are closed.
  Way runs() const {
    if (sees_.forwardIn != sees_.backwardIn) return sees_.forwardIn ? Way::kForward : Way::kBackward;
    return !sees_.forwardIn && control.running() ? lastWay_ : Way::kNone;
  }
  bool jammed() const { return jammed_; }
  // It ran the wrong way, or without being told, or did not leave the end
  bool wrongWay() const { return fault_; }
  bool notObeyed() const { return control.notObeyed() || fault_; }
  bool waitsForReset() const { return control.waitsForReset() || locked_; }

  uint32_t waitS(Way way, uint64_t now) const {
    const uint32_t rest = control.restLeftS(now), turn = turnLeftS(way, now);
    return rest > turn ? rest : turn;
  }

  void stop(const Inputs& in, uint64_t now) { control.order(false, in, now); }

  // A start the other way while it runs only stops it. Somebody has to ask again after the pause.
  WayNo start(Way way, Inputs in, uint64_t now) {
    in.contact = sees_.forwardIn || sees_.backwardIn;
    if (permit()) {
      if (way == way_) return WayNo::kNothing;
      stop(in, now);
      return WayNo::kTurning;
    }
    if (in.remote && !in.tripped && in.supplyOk && !in.contact) {
      if (locked_ || holding_ || pending_ != Pending::kNo) return WayNo::kResetThere;
      if (sees_.forwardEnd && sees_.backwardEnd) return WayNo::kBothEnds;
      if (atEnd(way)) return WayNo::kAtEnd;
      if (turnLeftS(way, now) && !control.waitsForReset()) return WayNo::kTurning;
    }
    if (!control.order(true, in, now)) return WayNo::kAskControl;
    way_ = way;
    orderedAt_ = now;
    wasIn_ = false;
    leftEnd_ = false;
    behindClearFrom_ = highFrom_ = 0;
    return WayNo::kNothing;
  }

  // Call this often, at least every 50 ms. in.contact is filled in here.
  void step(Inputs in, const WayInputs& sees, uint64_t now) {
    sees_ = sees;
    in.contact = sees.forwardIn || sees.backwardIn;
    if (!in.power || (!in.remote && !in.supplyOk)) {
      // Without the 24 V, or with their wire to the panel loose, nobody knows what the motor does on Local
      lastWay_ = Way::kNone;
      lastRan_ = now;
    } else if (in.contact) {
      lastWay_ = sees.forwardIn == sees.backwardIn ? Way::kNone : sees.forwardIn ? Way::kForward : Way::kBackward;
      lastRan_ = now;
    } else if (control.running()) {
      lastRan_ = now;
    }
    // When one of the usual reasons is there, the control stops it by itself in this very step
    if (permit() && in.power && in.remote && in.supplyOk && !in.tripped) watch(in, now);
    control.step(in, now);
    judge(in, now);
    // On Remote no contactor may come in without the permit. Right after a stop that means that the start
    // relay or a button for this way is stuck: at the start it could not be seen, because that end was reached.
    if (!in.power) {
      stood_ = false;
    } else if (!in.contact) {
      stood_ = in.remote;
    } else {
      if (stood_ && !permit() && in.remote) fail(in, now);
      stood_ = false;
    }
    watchReset(in, now);
  }

 private:
  static constexpr uint64_t kQuietMs = 300;       // no contactor may move before this
  static constexpr uint64_t kReasonMs = 150;      // relays let go one after the other
  static constexpr uint64_t kHoldMs = 2000;       // as in motor_logic.h: a power cut is known by then
  static constexpr uint64_t kAwayMs = 1000;
  static constexpr uint64_t kClearMs = 1000;
  static constexpr uint64_t kInrushMs = 3000;
  static constexpr uint64_t kJamMs = 1000;

  enum class Pending : uint8_t { kNo, kOpened, kBehind };

  bool atEnd(Way way) const { return way == Way::kForward ? sees_.forwardEnd : sees_.backwardEnd; }
  bool atOtherEnd(Way way) const { return way == Way::kForward ? sees_.backwardEnd : sees_.forwardEnd; }

  bool pulse(uint64_t now) const {
    return control.state() == State::kStarting && now - orderedAt_ >= kQuietMs &&
           now - orderedAt_ < kQuietMs + control.settings.startPulseMs;
  }
  uint32_t turnLeftS(Way way, uint64_t now) const {
    if (way == lastWay_) return 0;
    const uint64_t stood = now - lastRan_, wanted = uint64_t(settings.pauseS) * 1000;
    return stood < wanted ? uint32_t((wanted - stood + 999) / 1000) : 0;
  }

  void watch(const Inputs& in, uint64_t now) {
    const bool right = way_ == Way::kForward ? sees_.forwardIn : sees_.backwardIn;
    const bool wrong = way_ == Way::kForward ? sees_.backwardIn : sees_.forwardIn;
    const uint64_t since = now - orderedAt_;
    if (wrong || (right && since < kQuietMs)) return fail(in, now);
    if (atEnd(way_)) return stop(in, now);
    if (wasIn_ && !right) return ask(Pending::kOpened, in, now);
    wasIn_ = right;

    // The end that it came from has to open its switch, and must not come back: else it runs the wrong way
    if (!atOtherEnd(way_)) {
      if (!behindClearFrom_) behindClearFrom_ = now ? now : 1;
      if (now - behindClearFrom_ >= kClearMs) leftEnd_ = true;
    } else {
      behindClearFrom_ = 0;
      if (leftEnd_ || (settings.leaveEndS && since >= uint64_t(settings.leaveEndS) * 1000))
        return ask(Pending::kBehind, in, now);
    }

    if (!settings.jamMa || !in.currentKnown || in.currentMa <= settings.jamMa || since < kInrushMs) {
      highFrom_ = 0;
    } else if (!highFrom_) {
      highFrom_ = now;
    } else if (now - highFrom_ >= kJamMs) {
      jammed_ = true;
      stop(in, now);
      lock();
    }
  }

  // Stops at once. The reason is looked for a moment later, when all relays have settled.
  void ask(Pending what, const Inputs& in, uint64_t now) {
    pending_ = what;
    pendingFrom_ = now;
    stop(in, now);
  }
  void fail(const Inputs& in, uint64_t now) {
    fault_ = true;
    stop(in, now);
    lock();
  }

  void judge(const Inputs& in, uint64_t now) {
    if (pending_ != Pending::kNo && now - pendingFrom_ >= kReasonMs) {
      const bool explained = !in.power || !in.remote || !in.supplyOk || (pending_ == Pending::kOpened && atEnd(way_));
      if (!explained) {
        if (pending_ == Pending::kBehind) fault_ = true;
        holding_ = control.settings.resetThere;  // the red button, or a fault
      }
      pending_ = Pending::kNo;
    }
    if (!holding_) return;
    if (!in.power) {
      holding_ = false;  // a power cut
    } else if (now - pendingFrom_ >= kHoldMs) {
      holding_ = false;
      lock();
    }
  }

  void lock() { locked_ = control.settings.resetThere; }
  void watchReset(const Inputs& in, uint64_t now) {
    // As in motor_logic.h: with a loose 24 V wire R reads open too, and that is nobody who turned the selector
    if (!locked_ || !in.power || in.remote || in.tripped || !in.supplyOk) {
      awayFrom_ = 0;
    } else if (!awayFrom_) {
      awayFrom_ = now ? now : 1;
    } else if (now - awayFrom_ >= kAwayMs) {
      locked_ = fault_ = jammed_ = false;
    }
  }

  WayInputs sees_;
  Way way_ = Way::kNone, lastWay_ = Way::kNone;
  Pending pending_ = Pending::kNo;
  bool stood_ = false, wasIn_ = false, leftEnd_ = false, jammed_ = false, fault_ = false, locked_ = false, holding_ = false;
  uint64_t orderedAt_ = 0, lastRan_ = 0, pendingFrom_ = 0, awayFrom_ = 0, behindClearFrom_ = 0, highFrom_ = 0;
};

}  // namespace motor
