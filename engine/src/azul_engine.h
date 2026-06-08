#ifndef AZUL_PROJECT_AZUL_H
#define AZUL_PROJECT_AZUL_H

#include <pcg32.h>

#include <random>
#include <span>
#include <vector>

enum class TileColor : int8_t {
  kNone = -1,
  kBlue = 0,
  kYellow = 1,
  kRed = 2,
  kBlack = 3,
  kWhite = 4,
  kStartingPlayerMarker = 5
};

static inline constexpr int kMaxNumPlayers = 4;
static inline constexpr int kTerminalPlayerId = -1;
static inline constexpr int kChancePlayerId = -2;

static inline constexpr int kNumRegularColors = 5;
static inline constexpr TileColor kRegularColors[kNumRegularColors] = {
    TileColor::kBlue, TileColor::kYellow, TileColor::kRed, TileColor::kBlack,
    TileColor::kWhite};
static inline constexpr int kNumTilesPerColor = 20;

static inline constexpr int kMaxNumFactories = 2 * kMaxNumPlayers + 1;
static inline constexpr int kNumTilesPerFactory = 4;

static inline constexpr int kWallSize = 5;
static inline constexpr int kNumPatternLines = kWallSize;
static inline constexpr int kPatternLineCapacities[kNumPatternLines] = {1, 2, 3,
                                                                        4, 5};
static inline constexpr int kNumLines = kNumPatternLines + 1;
static inline constexpr int kFloorLineId = kNumPatternLines;
static inline constexpr int kFloorCapacity = 7;
static inline constexpr int kFloorPenalties[kFloorCapacity] = {-1, -1, -2, -2,
                                                               -2, -3, -3};

class TileGroup {
 public:
  TileGroup() = default;
  TileGroup(const TileGroup& other) = default;

  uint8_t GetCount(TileColor color) const;
  bool IsEmpty() const;

  void SetCount(TileColor color, uint8_t count);
  void AddCount(TileColor color, uint8_t count);
  void AddGroup(const TileGroup& other);
  void Clear();

 private:
  uint64_t data_ = 0;
};

struct PatternLine {
  TileColor color = TileColor::kNone;
  uint8_t count = 0;
};

struct PlayerBoard {
  PlayerBoard();

  void Reset();

  bool WallHasTileAt(int row, int col) const;
  int NumCompletedRows() const;
  bool CanPlaceColorInLine(TileColor color, int line_id) const;

  TileGroup HandleWallTiling();
  void HandleEndgameScoring();

  int score = 0;
  std::array<PatternLine, kNumPatternLines> pattern_lines = {};
  std::array<uint8_t, kWallSize> wall_rows = {};
  std::array<uint8_t, kWallSize> wall_cols = {};
  std::vector<TileColor> floor_line;
};

class AzulState {
 public:
  explicit AzulState(int num_players, std::optional<uint64_t> seed = std::nullopt);
  AzulState(const AzulState& other) = default;

  void SeedRNG(uint64_t seed);

  void Reset(std::optional<uint64_t> seed);
  void ApplyAction(int action);
  std::vector<int> LegalActions(int player) const;

  int ObservationSize() const;
  void Observe(int player, std::span<float> view) const;

  std::vector<double> Rewards() const;

  bool IsChanceNode() const;
  bool IsTerminal() const;

  std::unique_ptr<AzulState> Clone() const;

  int num_players() const { return num_players_; }
  int current_player() const { return cur_player_; }
  int starting_player() const { return starting_player_; }
  const TileGroup& bag() const { return bag_; }
  const TileGroup& discard() const { return discard_; }
  const std::vector<TileGroup>& tile_sources() const { return tile_sources_; }
  bool starting_player_marker_claimed() const {
    return starting_player_marker_claimed_;
  }
  const std::vector<PlayerBoard>& player_boards() const {
    return player_boards_;
  }

 private:
  void FillFactories();

  pcg32 rng_;
  const int num_players_;

  int cur_player_ = 0, starting_player_ = 0;
  TileGroup bag_, discard_;
  const int num_factories_;
  std::vector<TileGroup> tile_sources_;
  bool starting_player_marker_claimed_ = false;
  std::vector<PlayerBoard> player_boards_;
};

#endif  // AZUL_PROJECT_AZUL_H
