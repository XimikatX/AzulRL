#include "azul_engine.h"

#include <algorithm>
#include <format>
#include <random>
#include <span>

uint8_t TileGroup::GetCount(TileColor color) const {
  return (data_ >> (8 * static_cast<int>(color))) & 0xFFuLL;
}

bool TileGroup::IsEmpty() const { return data_ == 0; }

void TileGroup::SetCount(TileColor color, uint8_t count) {
  data_ &= ~(0xFFuLL << (8 * static_cast<int>(color)));
  data_ |= static_cast<uint64_t>(count) << (8 * static_cast<int>(color));
}

void TileGroup::AddCount(TileColor color, uint8_t count) {
  data_ += static_cast<uint64_t>(count) << (8 * static_cast<int>(color));
}

void TileGroup::AddGroup(const TileGroup& other) { data_ += other.data_; }

void TileGroup::Clear() { data_ = 0; }

PlayerBoard::PlayerBoard() { floor_line.reserve(kFloorCapacity); }

void PlayerBoard::Reset() {
  score = 0;
  pattern_lines.fill({TileColor::kNone, 0});
  wall_rows.fill(0);
  wall_cols.fill(0);
  floor_line.clear();
}

bool PlayerBoard::WallHasTileAt(int row, int col) const {
  return wall_rows[row] & (1 << col);
}

int PlayerBoard::NumCompletedRows() const {
  return std::ranges::count(wall_rows, 0b11111);
}

bool PlayerBoard::CanPlaceColorInLine(TileColor color, int line_id) const {
  if (line_id == kFloorLineId) return true;
  if (pattern_lines[line_id].count == 0) {
    int col = (line_id + static_cast<int>(color)) % kWallSize;
    return !(wall_rows[line_id] & (1 << col));
  }
  return pattern_lines[line_id].count < kPatternLineCapacities[line_id] &&
         pattern_lines[line_id].color == color;
}

static constexpr int kWallTilingPoints[(1 << kWallSize) - 1][kWallSize] = {
    {0, 0, 0, 0, 0},  // 00000
    {0, 2, 0, 0, 0},  // 10000
    {2, 0, 2, 0, 0},  // 01000
    {0, 0, 3, 0, 0},  // 11000
    {0, 2, 0, 2, 0},  // 00100
    {0, 3, 0, 2, 0},  // 10100
    {3, 0, 0, 3, 0},  // 01100
    {0, 0, 0, 4, 0},  // 11100
    {0, 0, 2, 0, 2},  // 00010
    {0, 2, 2, 0, 2},  // 10010
    {2, 0, 3, 0, 2},  // 01010
    {0, 0, 4, 0, 2},  // 11010
    {0, 3, 0, 0, 3},  // 00110
    {0, 4, 0, 0, 3},  // 10110
    {4, 0, 0, 0, 4},  // 01110
    {0, 0, 0, 0, 5},  // 11110
    {0, 0, 0, 2, 0},  // 00001
    {0, 2, 0, 2, 0},  // 10001
    {2, 0, 2, 2, 0},  // 01001
    {0, 0, 3, 2, 0},  // 11001
    {0, 2, 0, 3, 0},  // 00101
    {0, 3, 0, 3, 0},  // 10101
    {3, 0, 0, 4, 0},  // 01101
    {0, 0, 0, 5, 0},  // 11101
    {0, 0, 3, 0, 0},  // 00011
    {0, 2, 3, 0, 0},  // 10011
    {2, 0, 4, 0, 0},  // 01011
    {0, 0, 5, 0, 0},  // 11011
    {0, 4, 0, 0, 0},  // 00111
    {0, 5, 0, 0, 0},  // 10111
    {5, 0, 0, 0, 0},  // 01111
};

static constexpr int kCumulativeFloorPenalties[kFloorCapacity + 1] = {
    0, -1, -2, -4, -6, -8, -11, -14};

TileGroup PlayerBoard::HandleWallTiling() {
  TileGroup discard;
  for (int row = 0; row < kWallSize; ++row) {
    PatternLine& line = pattern_lines[row];
    if (line.count == kPatternLineCapacities[row]) {
      // Score points and place a tile on the wall
      int col = (row + static_cast<int>(line.color)) % kWallSize;
      int row_points = kWallTilingPoints[wall_rows[row]][col];
      int col_points = kWallTilingPoints[wall_cols[col]][row];
      if (row_points == 0 && col_points == 0) {
        score += 1;
      } else {
        score += row_points + col_points;
      }
      wall_rows[row] |= (1 << col);
      wall_cols[col] |= (1 << row);

      // Place the rest of the tiles in the discard and clear the line
      discard.AddCount(line.color, line.count - 1);
      line.color = TileColor::kNone;
      line.count = 0;
    }
  }

  // Allow negative scores for now
  score += kCumulativeFloorPenalties[floor_line.size()];
  for (const TileColor& color : floor_line) {
    if (color != TileColor::kStartingPlayerMarker) {
      discard.AddCount(color, 1);
    }
  }
  floor_line.clear();

  return discard;
}

static constexpr int kCompleteRowBonus = 2;
static constexpr int kCompleteColBonus = 7;
static constexpr int kCompleteColorBonus = 10;

void PlayerBoard::HandleEndgameScoring() {
  score += kCompleteRowBonus * NumCompletedRows();
  for (int col = 0; col < kWallSize; ++col) {
    if (wall_cols[col] == 0b11111) score += kCompleteColBonus;
  }
  for (const TileColor& color : kRegularColors) {
    int count = 0;
    for (int row = 0; row < kWallSize; ++row) {
      int col = (row + static_cast<int>(color)) % kWallSize;
      if (wall_rows[row] & (1 << col)) ++count;
    }
    if (count == kWallSize) score += kCompleteColorBonus;
  }
}

AzulState::AzulState(int num_players, std::optional<uint64_t> seed)
    : rng_(seed.value_or(std::random_device()())),
      num_players_(num_players),
      num_factories_(2 * num_players + 1),
      tile_sources_(num_factories_ + 1),
      player_boards_(num_players) {
  for (auto color : kRegularColors) bag_.SetCount(color, kNumTilesPerColor);
  FillFactories();
}

void AzulState::SeedRNG(uint64_t seed) {
  rng_.seed(seed);
}

void AzulState::Reset(std::optional<uint64_t> seed) {
  if (seed.has_value()) rng_.seed(*seed);
  cur_player_ = starting_player_ = 0;
  for (auto color : kRegularColors) bag_.SetCount(color, kNumTilesPerColor);
  discard_.Clear();
  for (TileGroup& source : tile_sources_) source.Clear();
  FillFactories();
  starting_player_marker_claimed_ = false;
  for (PlayerBoard& board : player_boards_) board.Reset();
}

struct PlayerMove {
  int source_id;
  TileColor color;
  int line_id;
};

PlayerMove ActionToMove(int action) {
  return {action / (kNumLines * kNumRegularColors),
          static_cast<TileColor>(action / kNumLines % kNumRegularColors),
          action % kNumLines};
}

int MoveToAction(const PlayerMove& move) {
  return move.source_id * kNumLines * kNumRegularColors +
         static_cast<int>(move.color) * kNumLines + move.line_id;
}

void AzulState::ApplyAction(int action) {
  if (IsChanceNode()) {
    FillFactories();
    starting_player_marker_claimed_ = false;
    cur_player_ = starting_player_;
    return;
  }

  const auto& [source_id, color, line_id] = ActionToMove(action);
  PlayerBoard& cur_board = player_boards_[cur_player_];

  // Take tiles from a factory/center
  int tile_count = tile_sources_[source_id].GetCount(color);
  tile_sources_[source_id].SetCount(color, 0);
  if (source_id == 0) {
    if (!starting_player_marker_claimed_) {
      starting_player_marker_claimed_ = true;
      starting_player_ = cur_player_;
      if (cur_board.floor_line.size() < kFloorCapacity) {
        /* Normally, we would need to put the tiles to the discard if the floor
         * is full, but not for the first player marker. */
        cur_board.floor_line.push_back(TileColor::kStartingPlayerMarker);
      }
    }
  } else {
    tile_sources_[0].AddGroup(tile_sources_[source_id]);
    tile_sources_[source_id].Clear();
  }

  // Place in the pattern line
  if (line_id != kFloorLineId) {
    PatternLine& line = cur_board.pattern_lines[line_id];
    line.color = color;
    int excess_count =
        line.count + tile_count - kPatternLineCapacities[line_id];
    line.count =
        std::min(line.count + tile_count, kPatternLineCapacities[line_id]);
    tile_count = excess_count;
  }

  // Place the excess (or all if line_id == kFloorLineId) in the floor line
  while (tile_count > 0 && cur_board.floor_line.size() < kFloorCapacity) {
    cur_board.floor_line.push_back(color);
    --tile_count;
  }
  if (tile_count > 0) {
    discard_.AddCount(color, tile_count);
  }

  bool end_of_round = true;
  for (const TileGroup& source : tile_sources_) {
    if (!source.IsEmpty()) {
      end_of_round = false;
      break;
    }
  }

  if (end_of_round) {
    for (PlayerBoard& board : player_boards_) {
      discard_.AddGroup(board.HandleWallTiling());
    }
    if (std::ranges::any_of(player_boards_,
                            [](const PlayerBoard& board) {
                              return board.NumCompletedRows() > 0;
                            }) ||
        (bag_.IsEmpty() && discard_.IsEmpty())) {
      for (PlayerBoard& board : player_boards_) board.HandleEndgameScoring();
      cur_player_ = kTerminalPlayerId;
    } else {
      cur_player_ = kChancePlayerId;
    }
  } else {
    cur_player_ = (cur_player_ + 1) % num_players_;
  }
}

std::vector<int> AzulState::LegalActions(int player) const {
  if (player != cur_player_ || IsTerminal()) return {};
  if (IsChanceNode()) return {0};  // dummy action
  const PlayerBoard& cur_board = player_boards_[cur_player_];
  std::vector<int> legal_actions;
  legal_actions.reserve(kMaxNumFactories * kNumRegularColors * kNumLines);
  for (int source_id = 0; source_id < tile_sources_.size(); ++source_id) {
    for (const TileColor& color : kRegularColors) {
      for (int line_id = 0; line_id < kNumLines; ++line_id) {
        if (tile_sources_[source_id].GetCount(color) > 0 &&
            cur_board.CanPlaceColorInLine(color, line_id)) {
          legal_actions.push_back(MoveToAction({source_id, color, line_id}));
        }
      }
    }
  }
  return legal_actions;
}

int AzulState::ObservationSize() const {
  return (1 + num_factories_) * kNumRegularColors + 1 +
         num_players_ * (1 + kNumPatternLines * (kNumRegularColors + 1) +
                         kWallSize * kWallSize + 2 * kWallSize + 2) +
         kNumRegularColors;
}

void AzulState::Observe(int player, std::span<float> view) const {
  auto it = view.begin();
  for (const TileColor& color : kRegularColors) {
    *it++ = static_cast<float>(tile_sources_[0].GetCount(color)) /
            kNumTilesPerColor;
  }
  for (int i = 0; i < num_factories_; ++i) {
    for (const TileColor& color : kRegularColors) {
      *it++ = static_cast<float>(tile_sources_[i + 1].GetCount(color)) /
              kNumTilesPerFactory;
    }
  }
  *it++ = static_cast<float>(!starting_player_marker_claimed_);
  for (int i = 0; i < num_players_; ++i) {
    const PlayerBoard& board = player_boards_[(player + i) % num_players_];
    *it++ = static_cast<float>(board.score);
    for (int row = 0; row < kNumPatternLines; ++row) {
      for (const TileColor& color : kRegularColors) {
        *it++ = static_cast<float>(board.pattern_lines[row].color == color);
      }
      *it++ = static_cast<float>(board.pattern_lines[row].count) /
              kPatternLineCapacities[row];
    }
    for (int row = 0; row < kWallSize; ++row) {
      for (int col = 0; col < kWallSize; ++col) {
        *it++ = static_cast<float>(board.WallHasTileAt(row, col));
      }
    }
    for (int row = 0; row < kWallSize; ++row) {
      *it++ = static_cast<float>(__builtin_popcountll(board.wall_rows[row])) /
              kWallSize;
    }
    for (int col = 0; col < kWallSize; ++col) {
      *it++ = static_cast<float>(__builtin_popcountll(board.wall_cols[col])) /
              kWallSize;
    }
    *it++ = static_cast<float>(board.floor_line.size()) / kFloorCapacity;
    *it++ = static_cast<float>(starting_player_marker_claimed_ &&
                               starting_player_ == (player + i) % num_players_);
  }
  for (const TileColor& color : kRegularColors) {
    *it++ = static_cast<float>(bag_.GetCount(color)) / kNumTilesPerColor;
  }
  // for (const TileColor& color : kRegularColors) {
  //   *it++ = static_cast<float>(discard_.GetCount(color)) / kNumTilesPerColor;
  // }
}

std::vector<double> AzulState::Rewards() const {
  std::vector<double> rewards(num_players_, 0.0);
  if (!IsTerminal()) return rewards;

  std::vector<std::pair<int, int>> scores_and_rows(num_players_);
  for (int i = 0; i < num_players_; ++i) {
    scores_and_rows[i] = {player_boards_[i].score,
                          player_boards_[i].NumCompletedRows()};
  }

  for (int i = 0; i < num_players_; ++i) {
    for (int j = 0; j < num_players_; ++j) {
      if (i == j) continue;
      if (scores_and_rows[i] > scores_and_rows[j]) {
        rewards[i] += 1.0;
        rewards[j] += -1.0;
      } else if (scores_and_rows[i] < scores_and_rows[j]) {
        rewards[i] += -1.0;
        rewards[j] += 1.0;
      }
    }
  }
  for (auto& reward : rewards) reward /= num_players_ - 1;

  return rewards;
}

bool AzulState::IsChanceNode() const { return cur_player_ == kChancePlayerId; }

bool AzulState::IsTerminal() const { return cur_player_ == kTerminalPlayerId; }

std::unique_ptr<AzulState> AzulState::Clone() const {
  return std::make_unique<AzulState>(*this);
}

void AzulState::FillFactories() {
  std::vector<TileColor> tiles;
  tiles.reserve(kNumRegularColors * kNumTilesPerColor);
  for (const TileColor& color : kRegularColors) {
    tiles.insert(tiles.end(), bag_.GetCount(color), color);
  }
  rng_.shuffle(tiles.begin(), tiles.end());

  if (tiles.size() < num_factories_ * kNumTilesPerFactory) {
    const auto bag_end = tiles.end();
    for (const TileColor& color : kRegularColors) {
      tiles.insert(tiles.end(), discard_.GetCount(color), color);
    }
    rng_.shuffle(bag_end, tiles.end());
    discard_.Clear();
  }

  auto refill_count =
      std::min<size_t>(tiles.size(), num_factories_ * kNumTilesPerFactory);
  for (int i = 0; i < refill_count; ++i) {
    tile_sources_[i / kNumTilesPerFactory + 1].AddCount(tiles[i], 1);
  }

  bag_.Clear();
  for (size_t i = refill_count; i < tiles.size(); ++i) {
    bag_.AddCount(tiles[i], 1);
  }
}
