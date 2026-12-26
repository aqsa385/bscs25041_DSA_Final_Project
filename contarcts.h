// contracts.h
// Shared definitions used by the game and server parts of the project.
//
// Member A works on the game engine.
// Member B works on the server, accounts, files and leaderboard.
// Both members should agree before changing this file.
//
// The two parts communicate through the structs below and IGameEngine.
// The server does not need to know how the game engine works internally.
//
// Engine rules:
// - Keep the engine focused on game logic. It should not read or write files
//   or use the network or system clock.
// - Get the time from Action::timeMs and the random seed from RunStartParams.
// - The same seed and actions should give the same game result.
// - The server calls the engine from one worker thread.
// - Read the current Config whenever an engine function is called.
//
// Server rules:
// - The server checks tokens, JSON, run limits and lock mode.
// - The engine checks game rules, moves, undo limits and game settings.
//
// File rules:
// - File structs are packed and must keep their exact sizes.
// - Do not add pointers, strings or vectors to file structs.
// - Initialize file records with Type variable = Type(); so their bytes start at zero.
// - Numbers use the machine's native byte order. The project VMs use x86 Linux.
//
// Build with: g++ -std=c++11 or newer.
#ifndef DREAMDUNGEON_CONTRACTS_H
#define DREAMDUNGEON_CONTRACTS_H

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

namespace dd {

// ===========================================================================
// 1. Constants
// ===========================================================================
constexpr char FILE_MAGIC[4] = {'D', 'R', 'D', 'G'};
constexpr uint16_t FORMAT_VERSION = 1;

constexpr size_t USERNAME_MAX = 32;  // bytes in a file field, including the final '\0'
constexpr size_t SALT_BYTES = 16;
constexpr size_t HASH_BYTES = 32;

constexpr uint64_t NO_OFFSET = UINT64_MAX;  // "not stored anywhere" marker

// ===========================================================================
// 2. Enums (each enum uses one byte)
// ===========================================================================
enum class Role : uint8_t { Player = 0, Admin = 1 };

enum class PlayerType : uint8_t { Unknown = 0, Aggressive = 1, Careful = 2, Explorer = 3 };

enum class LockMode : uint8_t { Normal = 0, ReadOnly = 1, Paused = 2 };

enum class FileKind : uint8_t {
    Players = 1,      // players.bin
    Events = 2,       // events.log
    Index = 3,        // index.bin
    Replays = 4,      // replays.huf
    Leaderboard = 5,  // leaderboard.bin
    Config = 6        // config.bin
};

enum class IndexKind : uint8_t { User = 1, Run = 2 };

enum class ActionType : uint8_t {
    Move = 1,       // step one tile in dir (walking into an enemy = attack, into a door = open if key)
    Attack = 2,     // hit the enemy in dir
    PickUp = 3,     // pick up the item on the current tile
    UsePotion = 4,  // arg = inventory slot (0 = first potion)
    OpenDoor = 5,   // open the locked door in dir (needs the key)
    Wait = 6        // skip the turn (enemies still move)
};
// Undo is NOT an ActionType: it has its own endpoint (POST /run/undo) and its own
// engine call, undo().

enum class Direction : uint8_t { None = 0, Up = 1, Down = 2, Left = 3, Right = 4 };

enum class EventType : uint8_t {
    RunStart = 1,     // value = seed low bits (informational)
    Move = 2,         // x,y = new position
    Attack = 3,       // player hits enemy: value = damage, extra = enemy id
    PlayerHurt = 4,   // player takes damage: value = damage, extra = enemy id (0 = other)
    EnemyMove = 5,    // x,y = new position, extra = enemy id
    EnemyKilled = 6,  // extra = enemy id
    ItemPickup = 7,   // value = item id
    PotionUsed = 8,   // value = health healed
    DoorOpened = 9,   // x,y = door tile
    ChestOpened = 10, // x,y = chest tile, value = item id inside (0 = gold)
    TrapTriggered = 11,  // x,y = trap tile, value = damage
    RoomEntered = 12,    // value = room id
    LevelChange = 13,    // value = new level number, extra = new PlayerType (as number)
    Undo = 14,           // an earlier action was undone
    PlayerDied = 15,
    RunEnd = 16          // value = final score
};

// Result of an engine request. The server uses the status and message
// when it sends a response to the browser.
enum class Status : uint8_t {
    Ok = 0,
    InvalidAction = 1,  // not allowed in this situation (e.g. no potion in that slot)
    Blocked = 2,        // wall / locked door / enemy in the way
    NothingToUndo = 3,
    UndoLimit = 4,      // maxUndoSteps reached
    RunNotStarted = 5,
    RunFinished = 6
};

// ===========================================================================
// 3. File structures (fixed size)
// ===========================================================================
#pragma pack(push, 1)

// Start of every binary file. 16 bytes.
struct FileHeader {
    char magic[4];         // always "DRDG"
    uint16_t version;      // FORMAT_VERSION
    uint16_t recordSize;   // sizeof one record of this file (0 only for replays.huf, which holds variable-size blobs)
    uint32_t recordCount;  // records currently stored (kept up to date on every write)
    uint8_t fileKind;      // FileKind
    uint8_t reserved[3];
};

// players.bin: one account. 128 bytes. Record n starts at 16 + n * 128.
struct PlayerRecord {
    char username[USERNAME_MAX];          // 32  zero padded, unique, case-sensitive
    uint8_t salt[SALT_BYTES];             // 16  random bytes, different per account
    uint8_t passwordHash[HASH_BYTES];     // 32  hash(salt + password); never the password
    uint8_t role;                         //  1  Role
    uint8_t banned;                       //  1  0/1
    uint8_t lastType;                     //  1  PlayerType from the player's latest run
    uint8_t reserved0;                    //  1
    int32_t bestScore;                    //  4
    uint32_t runsPlayed;                  //  4
    uint64_t createdAtMs;                 //  8  Unix time in milliseconds
    uint8_t reserved[28];                 // 28  room for future fields
};

// events.log: one game event. 32 bytes. Appended in order, never rewritten.
// The engine produces these; the server stores them and sends them to the
// browser during replay. (Huffman compresses runs of these records later.)
struct GameEvent {
    uint32_t runId;     //  4
    uint32_t seq;       //  4  0,1,2,... inside one run (RunStart is 0)
    uint32_t tMs;       //  4  milliseconds since the run started
    uint8_t type;       //  1  EventType
    uint8_t level;      //  1  dungeon level the event happened on (starts at 1)
    int16_t x;          //  2  tile column (or 0 if not relevant)
    int16_t y;          //  2  tile row    (or 0 if not relevant)
    int32_t value;      //  4  meaning depends on type (see EventType comments)
    int32_t extra;      //  4  meaning depends on type
    uint8_t reserved[6];//  6
};

// index.bin: lets us jump into the big files without scanning them. 88 bytes.
// One struct is used for both kinds of entries; `kind` says which fields matter.
struct IndexEntry {
    uint8_t kind;             //  1  IndexKind
    uint8_t reserved0[3];     //  3
    char username[USERNAME_MAX]; // 32  kind=User: the key. kind=Run: owner of the run
    uint32_t runId;           //  4  kind=Run: the key
    uint64_t offset;          //  8  User: byte offset of the record in players.bin
                              //     Run : byte offset of the run's first event in events.log.
                              //           A run's events are stored as ONE CONTIGUOUS BLOCK (written when
                              //           the run ends), so (offset, eventCount) is enough to read it back.
    uint64_t replayOffset;    //  8  Run : offset in replays.huf, or NO_OFFSET if not compressed yet
    uint32_t eventCount;      //  4  Run : number of events in events.log
    uint32_t replayBytes;     //  4  Run : compressed size in replays.huf (0 if none)
    uint32_t ownerRecord;     //  4  Run : record number of the owner in players.bin
    int32_t score;            //  4  Run : final score (0 while running)
    uint8_t finished;         //  1  Run : 0 = in progress, 1 = finished
    uint8_t finalType;        //  1  Run : PlayerType at the end
    uint8_t reserved1[6];     //  6
    uint64_t startedAtMs;     //  8  Run : Unix time in ms
};

// leaderboard.bin: saved scores, used to rebuild the AVL tree at start-up. 48 bytes.
struct LeaderboardEntry {
    char username[USERNAME_MAX];  // 32
    int32_t score;                //  4
    uint32_t runId;               //  4  the run that earned this score (for ghost replay)
    uint64_t achievedAtMs;        //  8
};

// config.bin: control-panel settings (header + exactly one Config). 64 bytes.
// The 10 settings from the project document, with the same defaults.
struct Config {
    uint32_t runsPerAccount;     //  1  X, default 5
    uint32_t limitWindowMinutes; //  2  Y, default 60
    int32_t startingHealth;      //  3  default 100
    float enemyDensity;          //  4  multiplier, default 1.0
    float trapDensity;           //  5  multiplier, default 1.0
    uint32_t potionDropPercent;  //  6  0..100, default 20
    uint32_t roomsBetweenChecks; //  7  N, default 3
    uint32_t dungeonRooms;       //  8  default 12
    uint32_t maxUndoSteps;       //  9  default 5
    uint8_t lockMode;            // 10  LockMode, default 0
    uint8_t reserved[27];
};

#pragma pack(pop)

static_assert(sizeof(FileHeader) == 16, "FileHeader must be 16 bytes");
static_assert(sizeof(PlayerRecord) == 128, "PlayerRecord must be 128 bytes");
static_assert(sizeof(GameEvent) == 32, "GameEvent must be 32 bytes");
static_assert(sizeof(IndexEntry) == 88, "IndexEntry must be 88 bytes");
static_assert(sizeof(LeaderboardEntry) == 48, "LeaderboardEntry must be 48 bytes");
static_assert(sizeof(Config) == 64, "Config must be 64 bytes");

static_assert(std::is_trivially_copyable<FileHeader>::value, "file struct must be plain data");
static_assert(std::is_trivially_copyable<PlayerRecord>::value, "file struct must be plain data");
static_assert(std::is_trivially_copyable<GameEvent>::value, "file struct must be plain data");
static_assert(std::is_trivially_copyable<IndexEntry>::value, "file struct must be plain data");
static_assert(std::is_trivially_copyable<LeaderboardEntry>::value, "file struct must be plain data");
static_assert(std::is_trivially_copyable<Config>::value, "file struct must be plain data");

// ===========================================================================
// 4. Helper functions used by both parts
// ===========================================================================

// Copy a std::string into a fixed char field (truncates, always zero-terminates,
// zero-fills the rest so the bytes on disk are deterministic).
inline void setString(char* dst, size_t capacity, const std::string& s) {
    std::memset(dst, 0, capacity);
    size_t n = s.size() < capacity - 1 ? s.size() : capacity - 1;
    std::memcpy(dst, s.data(), n);
}

inline std::string getString(const char* src, size_t capacity) {
    size_t n = 0;
    while (n < capacity && src[n] != '\0') ++n;
    return std::string(src, n);
}

inline FileHeader makeHeader(FileKind kind, uint16_t recordSize, uint32_t recordCount) {
    FileHeader h = FileHeader();
    std::memcpy(h.magic, FILE_MAGIC, 4);
    h.version = FORMAT_VERSION;
    h.recordSize = recordSize;
    h.recordCount = recordCount;
    h.fileKind = static_cast<uint8_t>(kind);
    return h;
}

// True if the header belongs to our format, the right kind of file, and (when
// expectedRecordSize != 0) the right record size. Use it when loading a file.
inline bool headerLooksValid(const FileHeader& h, FileKind kind, uint16_t expectedRecordSize) {
    if (std::memcmp(h.magic, FILE_MAGIC, 4) != 0) return false;
    if (h.version != FORMAT_VERSION) return false;
    if (h.fileKind != static_cast<uint8_t>(kind)) return false;
    if (expectedRecordSize != 0 && h.recordSize != expectedRecordSize) return false;
    return true;
}

// ---- Config defaults + validation (the admin PUT /admin/config uses these) ----
inline Config defaultConfig() {
    Config c = Config();
    c.runsPerAccount = 5;
    c.limitWindowMinutes = 60;
    c.startingHealth = 100;
    c.enemyDensity = 1.0f;
    c.trapDensity = 1.0f;
    c.potionDropPercent = 20;
    c.roomsBetweenChecks = 3;
    c.dungeonRooms = 12;
    c.maxUndoSteps = 5;
    c.lockMode = static_cast<uint8_t>(LockMode::Normal);
    return c;
}

// Returns true if every setting is in a sane range. Otherwise false, with a
// clear message in `error` that can go straight back to the admin page.
inline bool validateConfig(const Config& c, std::string& error) {
    if (c.runsPerAccount < 1 || c.runsPerAccount > 1000) {
        error = "Runs per account must be between 1 and 1000.";
        return false;
    }

    if (c.limitWindowMinutes < 1 || c.limitWindowMinutes > 10080) {
        error = "Limit window must be between 1 and 10080 minutes.";
        return false;
    }

    if (c.startingHealth < 1 || c.startingHealth > 10000) {
        error = "Starting health must be between 1 and 10000.";
        return false;
    }

    if (!(c.enemyDensity >= 0.0f && c.enemyDensity <= 10.0f)) {
        error = "Enemy density must be between 0 and 10.";
        return false;
    }

    if (!(c.trapDensity >= 0.0f && c.trapDensity <= 10.0f)) {
        error = "Trap density must be between 0 and 10.";
        return false;
    }

    if (c.potionDropPercent > 100) {
        error = "Potion drop rate must be between 0 and 100 percent.";
        return false;
    }

    if (c.roomsBetweenChecks < 1 || c.roomsBetweenChecks > 100) {
        error = "Rooms between adaptation checks must be between 1 and 100.";
        return false;
    }

    if (c.dungeonRooms < 3 || c.dungeonRooms > 100) {
        error = "Dungeon size must be between 3 and 100 rooms.";
        return false;
    }

    if (c.maxUndoSteps > 100) {
        error = "Max undo steps must be between 0 and 100.";
        return false;
    }

    if (c.lockMode > 2) {
        error = "Lock mode must be 0 (normal), 1 (read-only) or 2 (paused).";
        return false;
    }

    return true;
}

// ---- "Dungeon of the day": everyone gets the same seed on the same date ----
// yyyymmdd example: 20261212. Uses the splitmix64 mixing function so that
// neighbouring dates give very different seeds.
inline uint64_t dungeonOfDaySeed(uint32_t yyyymmdd) {
    uint64_t z = static_cast<uint64_t>(yyyymmdd) + 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

// ===========================================================================
// 5. Game data types (these are not saved directly to files)
// ===========================================================================

// One player action. The server checks the request before sending it here.
struct Action {
    ActionType type = ActionType::Wait;
    Direction dir = Direction::None;
    int32_t arg = 0;        // UsePotion: inventory slot
    uint64_t timeMs = 0;    // server clock when the request was applied (Unix ms)
};

// Information needed to start a new run.
struct RunStartParams {
    uint32_t runId = 0;                        // assigned by the server
    uint64_t seed = 0;                         // server's random seed, or dungeonOfDaySeed()
    PlayerType previousType = PlayerType::Unknown;  // style from the player's last run
    uint64_t startTimeMs = 0;                  // server clock at start (Unix ms)
};

// These counters help identify the player's playing style.
struct BehaviourStats {
    uint32_t enemiesFought = 0;
    uint32_t healthLost = 0;
    uint32_t roomsExplored = 0;
    uint32_t potionsUsed = 0;
    uint32_t chestsOpened = 0;
    uint64_t timeSpentMs = 0;
};

// Information returned when a run ends.
struct RunSummary {
    int32_t score = 0;
    uint32_t level = 1;
    int32_t health = 0;
    bool finished = false;       // reached the exit or died
    bool died = false;
    PlayerType type = PlayerType::Unknown;  // current classification
    BehaviourStats stats;
};

struct EngineResult {
    Status status = Status::Ok;
    std::string message;  // clear text for the player: what happened / what to do
    bool ok() const { return status == Status::Ok; }
};

// ===========================================================================
// 6. Game engine interface (Member A implements it, Member B uses it)
// ===========================================================================
//
// The server keeps one engine object for each active run.
//
// Game events are added to outEvents. Existing events are not removed.
// The server saves these events and uses them when showing a replay.
//
// stateJson() returns the game information used by the browser.
// Add new keys if needed, but do not rename or remove existing keys:
// {
//   "runId": 12, "level": 2, "turn": 41,
//   "health": 73, "maxHealth": 100, "score": 250, "undoLeft": 3,
//   "playerType": "aggressive",            // unknown | aggressive | careful | explorer
//   "player": {"x": 5, "y": 7},
//   "grid": ["#########", "#@..E..K#", ...],   // one string per row, letters not just colours:
//                                              // # wall  . floor  @ you  E enemy  K key
//                                              // D door  T trap   C chest  P potion  X exit
//                                              // ? hidden/fog
//   "inventory": [{"slot": 0, "name": "Health Potion", "count": 2}],
//   "messages": ["You hit the goblin for 4 damage."],   // what just happened
//   "finished": false
// }
class IGameEngine {
public:
    virtual ~IGameEngine() {}

    // Create level 1 and place the player. Emits RunStart (+ RoomEntered).
    virtual EngineResult start(const RunStartParams& params, const Config& cfg,
                               std::vector<GameEvent>& outEvents) = 0;

    // Apply one player action, then let the enemies take their turns.
    virtual EngineResult apply(const Action& action, const Config& cfg,
                               std::vector<GameEvent>& outEvents) = 0;

    // Undo the player's last action (limited by cfg.maxUndoSteps). Emits Undo.
    virtual EngineResult undo(const Config& cfg, std::vector<GameEvent>& outEvents) = 0;

    virtual std::string stateJson() const = 0;
    virtual bool finished() const = 0;
    virtual RunSummary summary() const = 0;
};

// Member A defines this in game/ (returns a new, not-yet-started engine).
// Until then, Member B uses a fake engine for server testing.
std::unique_ptr<IGameEngine> createGameEngine();

}  // namespace dd

#endif