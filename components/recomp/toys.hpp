// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <functional>
#include <string>
#include <vector>

namespace am3d::recomp::detail {

// The rules of the toy mods, see docs/mods/toy-kit.md. The runtime
// (components/recomp/toys_guest.cpp) moves the game's objects; these
// functions read only guest state and the toy's settings, so both peers
// of an online match and a replay do the same.

// "Key = Value" lines from a pack's settings, keys in any case. ';'
// starts a comment. A value that is not a whole number is skipped.
struct ToySettings {
    std::map<std::string, std::int32_t> values;
    std::int32_t get(const std::string& key, std::int32_t fallback) const;
};
ToySettings parse_toy_settings(const std::string& text);

// A small generator every peer seeds the same way.
struct ToyRandom {
    std::uint32_t state = 0x2545f491u;
    std::uint32_t next();
    // lo to hi, both included.
    std::int32_t range(std::int32_t lo, std::int32_t hi);
};

struct ToyPoint {
    std::int32_t x = 0;
    std::int32_t y = 0;
};

// Places the sarges stood. A toy that needs a spot on open ground picks
// one, since a sarge reached it.
struct ToySpots {
    std::array<ToyPoint, 256> points{};
    std::uint32_t count = 0;  // all noted, the newest 256 are kept
    std::array<std::uint32_t, 2> last{};  // clock of each sarge's last note
    std::array<bool, 2> noted{};
    // Keeps a sarge's place when at least gap_ms passed since that
    // sarge's last, so each sarge gets its share.
    void note(ToyPoint at, std::uint32_t now, int who = 0, std::uint32_t gap_ms = 500);
    bool empty() const { return count == 0; }
    ToyPoint pick(ToyRandom& random) const;
};

// Slipper Stampede: once the match has run start_ms, slippers and shoes
// stomp near the players. A shadow grows where a foot will land, the
// foot falls, blasts, rests and lifts away. Stomps come more often as
// time goes on.
struct StampedeSettings {
    std::int32_t start_ms = 180000;   // match time before the first stomp
    std::int32_t first_gap_ms = 6000; // between stomps at the start
    std::int32_t last_gap_ms = 1500;  // the shortest gap
    std::int32_t ramp_ms = 120000;    // how long the gap takes to shrink
    std::int32_t warn_ms = 1600;      // shadow before the fall
    std::int32_t fall_ms = 350;
    std::int32_t rest_ms = 700;
    std::int32_t rise_ms = 600;
    std::int32_t drop_height = 6000;
    std::int32_t near = 2500;         // how far from a sarge a foot lands
    std::int32_t radius = 1400;       // blast reach
    std::int32_t damage = 150;
};
StampedeSettings stampede_settings(const ToySettings& settings);

enum class StompPhase { idle, warning, falling, resting, rising };

struct Stomp {
    StompPhase phase = StompPhase::idle;
    ToyPoint at;
    std::int32_t heading = 0;  // 0 to 4095
    std::uint32_t kind = 0;    // which foot model
    std::uint32_t since = 0;
};

struct StampedeState {
    std::uint32_t begun = 0;       // clock when the match was first seen
    std::uint32_t next = 0;        // clock of the next stomp, 0 before the first
    std::array<Stomp, 3> stomps{};
};

// What one update did to one stomp.
struct StompChange {
    bool began = false;   // shadow placed at at
    bool fell = false;    // the foot starts its fall
    bool blast = false;   // the foot hit the ground
    bool gone = false;    // foot and shadow are put away
    std::int32_t height = 0;    // foot above the ground while it moves
    std::int32_t shadow = 0;    // 0 to 4096, how grown the shadow is
};

// Runs the stampede to now. targets are the sarges' places. Fills one
// change a stomp.
void stampede_update(StampedeState& state, const StampedeSettings& settings, std::uint32_t now,
                     const ToyPoint* targets, int target_count, ToyRandom& random,
                     std::array<StompChange, 3>& changes);

// Pad record bits, as the game's record at 0x800dd748 holds them.
constexpr std::uint16_t toy_pad_up = 0x0010u;
constexpr std::uint16_t toy_pad_right = 0x0020u;
constexpr std::uint16_t toy_pad_down = 0x0040u;
constexpr std::uint16_t toy_pad_left = 0x0080u;
constexpr std::uint16_t toy_pad_triangle = 0x1000u;
constexpr std::uint16_t toy_pad_circle = 0x2000u;
constexpr std::uint16_t toy_pad_cross = 0x4000u;
constexpr std::uint16_t toy_pad_square = 0x8000u;

// The sine of an angle, 4096 to the circle, 4096 to one.
std::int32_t toy_sine(std::int32_t angle);
std::int32_t toy_cosine(std::int32_t angle);

// Bowling Ball: a bowling pin turns up where a sarge has been. The sarge
// who reaches it stands and aims with Left and Right, and lets go with X
// or Square. A giant ball rolls out along the aim, over the ground,
// knocking over everyone it passes, until it has gone its range, hits a
// steep rise or leaves the map.
struct BowlingSettings {
    std::int32_t first_pin_ms = 40000;  // match time before the first pin
    std::int32_t pin_gap_ms = 45000;    // after a roll, before the next pin
    std::int32_t pickup = 450;          // how near a sarge takes the pin
    std::int32_t aim_ms = 8000;         // the ball goes by itself after this
    std::int32_t turn_speed = 1400;     // aim turn a second, 4096 to the circle
    std::int32_t speed = 5200;          // ball travel a second
    std::int32_t range = 70000;
    std::int32_t climb = 450;           // a rise this steep in one step stops it
    std::int32_t start = 900;           // the ball starts this far ahead
    std::int32_t hit_every_ms = 250;
    std::int32_t radius = 900;          // reach of each hit
    std::int32_t damage = 45;           // each hit, at the centre
    std::int32_t rest_ms = 1200;        // the stopped ball stays this long
    std::int32_t ball_size = 650;       // the model's radius: it rides this high
};
BowlingSettings bowling_settings(const ToySettings& settings);

enum class BowlingPhase { waiting, pin, aiming, rolling, resting };

struct BowlingState {
    BowlingPhase phase = BowlingPhase::waiting;
    std::uint32_t begun = 0;  // clock when the match was first seen
    std::uint32_t since = 0;  // clock when this phase began
    std::uint32_t last = 0;   // clock of the last update
    std::uint32_t next_hit = 0;
    ToyPoint pin;
    std::uint32_t player = 0;
    std::int32_t heading = 0;  // 4096 to the circle; 0 is +y, 1024 is +x
    std::uint16_t held = 0;
    bool armed = false;        // the release buttons were up since aiming began
    ToyPoint ball;
    std::int32_t travelled = 0;
    std::int32_t spin = 0;     // the ball's roll, 4096 to the circle
};

struct BowlingChange {
    bool pin_shown = false;   // the pin appears at state.pin
    bool aim_began = false;   // state.player aims; the pin goes
    bool aimed = false;       // the heading changed
    bool released = false;    // the ball starts at state.ball
    bool rolled = false;      // the ball moved to state.ball
    bool hit = false;         // knock over everyone near the ball
    bool done = false;        // the ball goes away
};

// One sarge as the bowling rules see it.
struct BowlingSarge {
    bool present = false;
    ToyPoint at;
    std::int32_t heading = 0;
    std::uint16_t held = 0;
};

void bowling_update(BowlingState& state, const BowlingSettings& settings, std::uint32_t now,
                    const BowlingSarge* sarges, int sarge_count, ToySpots& spots, ToyRandom& random,
                    BowlingChange& change);
// The ground rose too steeply, or the ball left the map: it stops.
void bowling_stop(BowlingState& state, std::uint32_t now, BowlingChange& change);

// Lava: glowing patches open where sarges have walked, away from where
// they stand now, and keep growing all match. Anyone in a patch is
// burned a little every BurnEveryMs, more near its middle.
constexpr int lava_sizes = 6;
constexpr int lava_patches = 8;

struct LavaSettings {
    std::int32_t first_ms = 30000;     // match time before the first patch
    std::int32_t gap_ms = 25000;       // between new patches
    std::int32_t grow_ms = 12000;      // between sizes of one patch
    std::int32_t most = 6;             // patches at once, up to 8
    std::int32_t keep_away = 2500;     // a new patch opens this far from every sarge
    std::int32_t burn_every_ms = 500;
    std::int32_t damage = 10;          // each burn at a patch's middle
    std::array<std::int32_t, lava_sizes> radius{600, 1000, 1500, 2000, 2600, 3200};
};
LavaSettings lava_settings(const ToySettings& settings);

struct LavaPatch {
    bool open = false;
    ToyPoint at;
    int size = 0;           // 0 to lava_sizes - 1
    std::uint32_t grew = 0; // clock of the last growth
};

struct LavaState {
    std::uint32_t begun = 0;
    std::uint32_t next_patch = 0;
    std::uint32_t next_burn = 0;
    std::array<LavaPatch, lava_patches> patches{};
};

struct LavaChange {
    std::array<bool, lava_patches> opened{};
    std::array<bool, lava_patches> grew{};
    bool burn = false;  // burn every open patch now
};

void lava_update(LavaState& state, const LavaSettings& settings, std::uint32_t now, const ToyPoint* sarges,
                 int sarge_count, const ToySpots& spots, ToyRandom& random, LavaChange& change);

// A climbable toy's floors, in its own frame: x across, y from front to
// back, z up from where it stands. From settings lines
//   Floor = x0, y0, x1, y1, low, high, rise
// rise 0 is flat at high; 1 climbs from low at y0 to high at y1; 2 the
// other way; 3 from low at x0 to high at x1; 4 the other way. A later
// floor covers an earlier one.
struct ToyFloor {
    std::int32_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    std::int32_t low = 0, high = 0;
    int rise = 0;
};
std::vector<ToyFloor> parse_toy_floors(const std::string& text);
// The floor height at a point of the toy's frame; false outside every
// floor.
bool toy_floor_at(const std::vector<ToyFloor>& floors, std::int32_t x, std::int32_t y, std::int32_t& height);
// The world point in the frame of a toy standing at origin, turned by
// heading (0 faces its front to -y, as a model made along +y faces).
ToyPoint toy_local(ToyPoint world, ToyPoint origin, std::int32_t heading);

// Lunchbox Drop: a lunchbox falls where sarges have walked, after a
// shadow, and crushes whoever is under it. It holds a dollhouse to climb,
// with a weapon at the top. Some time after it landed, or soon after
// the weapon is taken, it lifts away and the floors go.
struct LunchboxSettings {
    std::int32_t first_ms = 60000;   // match time before the first drop
    std::int32_t gap_ms = 90000;     // from one lunchbox leaving to the next drop
    std::int32_t warn_ms = 2500;     // shadow before it falls
    std::int32_t fall_ms = 700;
    std::int32_t drop_height = 9000;
    std::int32_t stand_ms = 60000;   // it stays this long at most
    std::int32_t after_prize_ms = 8000;  // and this long after the weapon is taken
    std::int32_t leave_ms = 1500;
    std::int32_t open_ms = 5000;     // landed shut, the lid swings open this long
    std::int32_t unfold_ms = 1500;   // then the dollhouse pops up; floors and weapon after
    std::int32_t away_ms = 1500;     // then the lunchbox lifts away, leaving the dollhouse
    std::int32_t hinge_y = 1800, hinge_z = 700;  // the lid's hinge, in the lunchbox's frame
    std::int32_t damage = 120;       // under it as it lands
    std::int32_t radius = 3000;
    std::int32_t step = 320;         // the highest step a sarge can climb
    std::int32_t scale_up = 1300;    // pushing against a ledge this high,
    std::int32_t scale_up_ms = 1000; // this long, climbs it
    std::int32_t keep_away = 4000;   // it falls this far from every sarge
    std::int32_t flat = 400;         // ground under it may vary this much
    std::int32_t prize = 6;          // item case: 4 mortar, 5 bazooka, 6 flamethrower
    std::int32_t ammo = 10;          // shots in the prize
    std::int32_t pickup = 450;       // how near the prize a sarge takes it
    std::int32_t prize_x = -900, prize_y = 950;  // on the top floor
};
LunchboxSettings lunchbox_settings(const ToySettings& settings);

enum class LunchboxPhase { waiting, warning, falling, standing, leaving };

struct LunchboxState {
    LunchboxPhase phase = LunchboxPhase::waiting;
    std::uint32_t begun = 0;
    std::uint32_t since = 0;
    std::uint32_t next = 0;        // clock of the next drop
    std::uint32_t prize_gone = 0;  // clock the weapon was taken, 0 before
    ToyPoint at;
    std::int32_t heading = 0;
    bool opened = false;           // the dollhouse is up
};

struct LunchboxChange {
    bool want_spot = false;  // time to drop: the runtime picks a spot
    bool fell = false;       // the shadow is done, the box falls
    bool landed = false;     // blast; it lies shut
    bool opened = false;     // open, the dollhouse up: floors and weapon out
    bool left = false;       // the box starts to rise, floors go
    bool gone = false;       // all hidden
    std::int32_t height = 0; // box above the ground
    std::int32_t shadow = 0; // 0 to 4096
    std::int32_t lid = 0;    // 0 shut to 4096 open
    std::int32_t unfold = 0; // the dollhouse, 0 flat to 4096 up
    std::int32_t box_lift = 0;  // the box and lid alone, above the rest, lifting away
    bool box_gone = false;      // the box and lid are away; hide them
};

void lunchbox_update(LunchboxState& state, const LunchboxSettings& settings, std::uint32_t now,
                     LunchboxChange& change);
// The runtime found a spot: the shadow appears there.
void lunchbox_drop(LunchboxState& state, ToyPoint at, std::int32_t heading, std::uint32_t now);
// No spot this time: try again a little later.
void lunchbox_retry(LunchboxState& state, std::uint32_t now);
void lunchbox_prize_taken(LunchboxState& state, std::uint32_t now);
bool lunchbox_floors_up(const LunchboxState& state);

// Bead Maze: a wire loops across the map, high in the sky between stops
// where it dips to the ground. Beads slide along it. A sarge who walks
// into a bead at a stop rides it, fast, and pulls back (Down) to let go.
// An empty bead creeps along so the next rider finds it at a stop.
struct ToyPoint3 {
    std::int32_t x = 0, y = 0, z = 0;
};

constexpr int bead_most = 8;
constexpr int wire_most = 24;

struct BeadSettings {
    std::int32_t first_ms = 20000;  // match time before the wire appears
    std::int32_t stops = 8;         // where it dips to the ground, 3 to 8
    std::int32_t high = 2600;       // the wire above the ground between stops
    std::int32_t low = 300;         // the wire above the ground at a stop
    std::int32_t clear = 700;       // and at least this elsewhere
    std::int32_t piece = 8000;      // the longest straight piece of wire
    std::int32_t beads = 6;         // 1 to 8
    std::int32_t slow = 1500;       // an empty bead, a second
    std::int32_t pause_ms = 4000;   // an empty bead waits this long at each stop
    std::int32_t rebuild_ms = 90000;  // then the wire moves to where the sarges have been since, 0 never
    std::int32_t fast = 4200;       // a bead with a rider, a second
    std::int32_t board = 700;       // how near a bead a sarge gets on
    std::int32_t reach = 900;       // the highest a bead can be above a sarge's feet to get on
    std::int32_t hop_ms = 2000;     // after letting go, before riding again
    std::int32_t ride_ms = 20000;   // after this, the bead lets its rider off at the next stop
    std::int32_t bead_size = 280;   // the bead's radius; the rider stands on it
};
BeadSettings bead_settings(const ToySettings& settings);

// Stops spread over where sarges have walked, the farthest from each
// other, in order round their middle.
std::vector<ToyPoint> bead_stops(const ToySpots& spots, int count);
// The wire through the stops as a loop of points: low at each stop, high
// between, never nearer the ground than clear except at a stop, and no
// straight piece longer than piece (or a longer one if that would need
// more than wire_most pieces).
std::vector<ToyPoint3> bead_wire(const std::vector<ToyPoint>& stops,
                                 const std::function<std::int32_t(std::int32_t, std::int32_t)>& ground,
                                 const BeadSettings& settings);

struct BeadState {
    std::uint32_t begun = 0;
    std::uint32_t last = 0;
    std::vector<ToyPoint3> wire;       // a loop: the last point joins the first
    std::vector<std::int64_t> starts;  // the distance along the wire to each point
    std::int64_t length = 0;
    std::array<std::int64_t, bead_most> along{};  // thousandths of a unit along the wire
    std::array<int, bead_most> rider{-1, -1, -1, -1, -1, -1, -1, -1};
    std::array<std::uint32_t, bead_most> ride_since{};
    std::array<std::uint32_t, bead_most> wait_until{};
    std::uint32_t built = 0;
    std::array<std::uint32_t, 2> hop_until{};
    std::vector<std::int64_t> stop_along;  // the distance along the wire to each stop
    // A sarge gets on when it comes to a bead, not while it stays by one:
    // the one let off at a stop, or standing where the wire appears.
    std::array<bool, 2> near{};
    bool fresh = false;
};

struct BeadChange {
    bool want_wire = false;  // time to build or move: the runtime picks stops and calls bead_set_wire
    std::array<bool, 2> boarded{};
    std::array<bool, 2> hopped{};
    std::array<bool, 2> leapt{};  // let go with Square: the sarge jumps off forward
};

// stops: the wire points where it dips to the ground, as bead_wire put them.
void bead_set_wire(BeadState& state, const BeadSettings& settings, std::vector<ToyPoint3> wire,
                   const std::vector<ToyPoint>& stops = {});
ToyPoint3 bead_point(const BeadState& state, std::int64_t along);
// A bead's place and the way the wire runs there (4096 to one).
ToyPoint3 bead_at(const BeadState& state, int bead, ToyPoint3* direction = nullptr);
// sarges: feet; pressed: buttons pressed since the last update.
void bead_update(BeadState& state, const BeadSettings& settings, std::uint32_t now, const ToyPoint3* sarges,
                 int sarge_count, const std::uint32_t* pressed, BeadChange& change);
int bead_ridden_by(const BeadState& state, int player);

// Jack-in-the-Box: a game of hot potato. One sarge carries a wound-up
// jack-in-the-box over its head and passes it by touching the other.
// When the fuse runs out the jack pops and flattens whoever holds it,
// who loses a life. The sarge without the box can step on an event star:
// a combo of buttons to press in order, or Simon Says, tiles to walk on
// in order. A won event takes time off the fuse; a lost one mixes up
// that sarge's controls for a while.
constexpr int jack_combo_most = 8;
constexpr int jack_tiles = 4;

struct JackSettings {
    std::int32_t lives = 3;
    std::int32_t start_ms = 15000;     // match time before the first box
    std::int32_t fuse_ms = 40000;      // a new box
    std::int32_t pass_reach = 700;     // how near the other sarge the box passes
    std::int32_t pass_back_ms = 3000;  // the box cannot come straight back
    std::int32_t pop_ms = 3000;        // after a pop, before the next box
    std::int32_t fall_ms = 400;        // the block's drop onto its holder
    std::int32_t hover = 1700;         // it hangs this high over the holder
    std::int32_t damage = 300;         // the pop, at the holder
    std::int32_t event_gap_ms = 12000; // between events
    std::int32_t event_reach = 600;    // stepping on the star
    std::int32_t bonus_ms = 8000;      // a won event takes this off the fuse
    std::int32_t combo_length = 5;
    std::int32_t combo_ms = 7000;
    std::int32_t simon_length = 3;
    std::int32_t simon_ms = 15000;
    std::int32_t simon_spread = 1500;  // the tiles this far from the star
    std::int32_t tile_size = 450;      // half a tile's width
    std::int32_t scramble_ms = 12000;  // a lost event mixes up the controls this long
};
JackSettings jack_settings(const ToySettings& settings);

enum class JackPhase { waiting, held, popping, over };
enum class JackEvent { none, combo, simon };

struct JackState {
    JackPhase phase = JackPhase::waiting;
    std::uint32_t begun = 0;
    std::uint32_t since = 0;
    std::uint32_t last = 0;
    int holder = 0;
    std::int32_t fuse = 0;  // milliseconds left
    std::uint32_t pass_after = 0;
    std::array<std::int32_t, 2> lives{};
    int winner = -1;
    // The event.
    JackEvent event = JackEvent::none;
    ToyPoint event_at;
    int player = -1;  // who is doing it, -1 while it waits
    std::uint32_t event_since = 0;
    std::uint32_t next_event = 0;
    std::array<std::uint16_t, jack_combo_most> combo{};
    std::array<std::int8_t, jack_combo_most> simon{};
    int length = 0;
    int progress = 0;
    int on_tile = -1;
    std::array<std::uint32_t, 2> scrambled_until{};
};

struct JackChange {
    bool started = false;   // the first box, to holder
    bool passed = false;
    bool popped = false;    // flatten the holder
    bool next_box = false;
    bool over = false;
    bool want_event = false;  // the runtime picks a spot and calls jack_open_event
    bool event_began = false;
    bool event_won = false;
    bool event_lost = false;
    bool event_closed = false;
};

// The tile under a point, 0 to 3 (+x, +y, -x, -y of the star), or -1.
int jack_tile_at(const JackState& state, const JackSettings& settings, ToyPoint at);
ToyPoint jack_tile_centre(const JackState& state, const JackSettings& settings, int tile);
void jack_open_event(JackState& state, const JackSettings& settings, ToyPoint at, ToyRandom& random);
// sarges: feet; pressed: buttons pressed since the last update.
void jack_update(JackState& state, const JackSettings& settings, std::uint32_t now, const ToyPoint3* sarges,
                 int sarge_count, const std::uint32_t* pressed, ToyRandom& random, JackChange& change);
bool jack_scrambled(const JackState& state, int player, std::uint32_t now);
// Up for Down and Left for Right, in each half of a pad word.
std::uint32_t jack_scramble(std::uint32_t word);
// The lines for one player's screen, in the game's small font.
std::vector<std::string> jack_lines(const JackState& state, const JackSettings& settings, int player,
                                    std::uint32_t now);

}  // namespace am3d::recomp::detail
