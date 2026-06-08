
#include <pybind11/native_enum.h>
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <span>

#include "azul_engine.h"
#include "mcts.h"

namespace py = pybind11;

PYBIND11_MODULE(_azul_engine, m) {
  py::native_enum<TileColor>(m, "TileColor", "enum.IntEnum")
      .value("NONE", TileColor::kNone)
      .value("BLUE", TileColor::kBlue)
      .value("YELLOW", TileColor::kYellow)
      .value("RED", TileColor::kRed)
      .value("BLACK", TileColor::kBlack)
      .value("WHITE", TileColor::kWhite)
      .value("STARTING_PLAYER_MARKER", TileColor::kStartingPlayerMarker)
      .export_values()
      .finalize();

  m.attr("MAX_PLAYERS") = kMaxNumPlayers;
  m.attr("REGULAR_COLORS") = std::vector<TileColor>(std::begin(kRegularColors),
                                                    std::end(kRegularColors));
  m.attr("WALL_SIZE") = kWallSize;
  m.attr("FLOOR_CAPACITY") = kFloorCapacity;

  py::class_<TileGroup>(m, "TileGroup")
      .def(py::init<>())
      .def("get_count", &TileGroup::GetCount)
      .def("is_empty", &TileGroup::IsEmpty)
      .def("to_dict", [](const TileGroup& group) {
        py::dict dict;
        for (const TileColor& color : kRegularColors) {
          dict[py::cast(color)] = group.GetCount(color);
        }
        return dict;
      });

  py::class_<PatternLine>(m, "PatternLine")
      .def_readonly("color", &PatternLine::color)
      .def_readonly("count", &PatternLine::count);

  py::class_<PlayerBoard>(m, "PlayerBoard")
      .def_readonly("score", &PlayerBoard::score)
      .def_readonly("pattern_lines", &PlayerBoard::pattern_lines)
      .def_property_readonly("wall",
                             [](const PlayerBoard& board) {
                               py::array_t<bool> wall({kWallSize, kWallSize});
                               auto r = wall.mutable_unchecked<2>();
                               for (int row = 0; row < kWallSize; ++row) {
                                 for (int col = 0; col < kWallSize; ++col) {
                                   r(row, col) = board.WallHasTileAt(row, col);
                                 }
                               }
                               return wall;
                             })
      .def_readonly("floor_line", &PlayerBoard::floor_line);

  py::class_<AzulState>(m, "AzulState")
      .def(py::init<int, std::optional<uint64_t>>(), py::arg("num_players"),
           py::arg("seed") = py::none())
      .def("reset", &AzulState::Reset)
      .def("apply_action", &AzulState::ApplyAction)
      .def("legal_actions", &AzulState::LegalActions)
      .def_property_readonly("observation_size", &AzulState::ObservationSize)
      .def("observe",
           [](const AzulState& state, int player, py::array_t<float>& array) {
             auto data_ptr = static_cast<float*>(array.request().ptr);
             state.Observe(player, {data_ptr, data_ptr + array.size()});
           })
      .def("is_chance_node", &AzulState::IsChanceNode)
      .def("is_terminal", &AzulState::IsTerminal)
      .def("__copy__", &AzulState::Clone)
      .def_property_readonly("num_players", &AzulState::num_players)
      .def_property_readonly("current_player", &AzulState::current_player)
      .def_property_readonly("bag", &AzulState::bag)
      .def_property_readonly("discard", &AzulState::discard)
      .def_property_readonly(
          "center",
          [](const AzulState& state) { return state.tile_sources()[0]; })
      .def_property_readonly("factories",
                             [](const AzulState& state) {
                               return std::vector<TileGroup>(
                                   state.tile_sources().begin() + 1,
                                   state.tile_sources().end());
                             })
      .def_property_readonly("starting_player_marker_claimed",
                             &AzulState::starting_player_marker_claimed)
      .def_property_readonly("player_boards", &AzulState::player_boards);

  py::class_<MCTSAgent>(m, "MCTSAgent")
      .def(py::init<int, double>(), py::arg("num_rollouts"), py::arg("uct_c"))
      .def("search", &MCTSAgent::Search, py::arg("state"),
           py::arg("num_simulations"));
}
