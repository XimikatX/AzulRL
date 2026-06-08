#! python3
import random

from azul_engine import *

COLOR_TO_CHAR = {
    TileColor.NONE: "?",
    TileColor.BLUE: "U",
    TileColor.YELLOW: "Y",
    TileColor.RED: "R",
    TileColor.BLACK: "B",
    TileColor.WHITE: "W",
    TileColor.STARTING_PLAYER_MARKER: "1"
}

CHAR_TO_COLOR = {
    "U": TileColor.BLUE,
    "Y": TileColor.YELLOW,
    "R": TileColor.RED,
    "B": TileColor.BLACK,
    "W": TileColor.WHITE
}

COLOR_TO_ANSI_FILL = {
    TileColor.NONE: "",
    TileColor.BLUE: "\033[0;97;44m",
    TileColor.YELLOW: "\033[1;31;103m",
    TileColor.RED: "\033[0;97;101m",
    TileColor.BLACK: "\033[0;96;40m",
    TileColor.WHITE: "\033[1;36;107m",
    TileColor.STARTING_PLAYER_MARKER: "\033[1;34;107m"
}

COLOR_TO_ANSI_OUTLINE = {
    TileColor.NONE: "",
    TileColor.BLUE: "\033[0;94m",
    TileColor.YELLOW: "\033[0;93m",
    TileColor.RED: "\033[0;91m",
    TileColor.BLACK: "\033[0;90m",
    TileColor.WHITE: "\033[0;97m",
    TileColor.STARTING_PLAYER_MARKER: "\033[0;35m"
}


def format_tile(color: TileColor, fill=True):
    return f"{COLOR_TO_ANSI_FILL[color] if fill else COLOR_TO_ANSI_OUTLINE[color]}[{COLOR_TO_CHAR[color]}]\033[0m"


def format_source(source: TileGroup, fill=True):
    source_dict = source.to_dict()
    tile_strings = []
    for c in REGULAR_COLORS:
        count = source_dict[c]
        if count == 0:
            tile_strings.append("   . ")
        elif count == 1:
            tile_strings.append(f"  {format_tile(c, fill)}")
        else:
            tile_strings.append(f"\033[1;97m{count:>2}{format_tile(c, fill)}")

    return " ".join(tile_strings)


FLOOR_PENALTIES = [-1, -1, -2, -2, -2, -3, -3]


def print_state(state: AzulState):
    state_str = f" Tile Sources ".center(39
                                         if state.starting_player_marker_claimed
                                         else 45, "-") + "\n"
    state_str += " Center: " + format_source(state.center)
    if not state.starting_player_marker_claimed:
        state_str += "  \033[1;97m+" + format_tile(TileColor.STARTING_PLAYER_MARKER)
    state_str += "\n"

    for i, factory in enumerate(state.factories, start=1):
        state_str += f"     #{i}: " + format_source(factory) + "\n"
    state_str += "\n"

    player_ids = range(state.num_players)
    boards = state.player_boards

    player_titles = []
    for i in player_ids:
        if i == state.current_player:
            player_titles.append(f" \033[1;30;107mPlayer {i}\033[0m ".center(49, "-"))
        else:
            player_titles.append(f" Player {i} ".center(34, "-"))
    state_str += "|".join(player_titles) + "\n"
    state_str += "|".join(f" Score: {boards[i].score}".ljust(34) for i in player_ids) + "\n"

    for row in range(5):
        for i in player_ids:
            state_str += " "
            state_str += "   " * (4 - row)
            state_str += " . " * (row + 1 - boards[i].pattern_lines[row].count)
            state_str += \
                format_tile(boards[i].pattern_lines[row].color) * boards[i].pattern_lines[row].count

            state_str += "  "
            wall_colors = REGULAR_COLORS[-row:] + REGULAR_COLORS[:-row]
            for col, tile in enumerate(wall_colors):
                state_str += format_tile(wall_colors[col], fill=boards[i].wall[row, col])

            state_str += " |" if i != player_ids[-1] else "\n"

    for i in player_ids:
        state_str += "        \033[34m"
        state_str += " ".join(map(str, FLOOR_PENALTIES))
        state_str += "\033[0m"
        state_str += "      |" if i != player_ids[-1] else "\n"

    for i in player_ids:
        state_str += " Floor: "
        for tile in boards[i].floor_line:
            state_str += format_tile(tile)
        for _ in range(7 - len(boards[i].floor_line)):
            state_str += " . "
        state_str += "     |" if i != player_ids[-1] else "\n"

    state_str += "|".join("-" * 34 for _ in player_ids) + "\n"
    state_str += " Bag: " + format_source(state.bag, fill=False) + "\n" + \
                 " Lid: " + format_source(state.discard, fill=False) + "\n"

    print(state_str)


def main():
    state = AzulState(num_players=2, seed=43)
    random.seed(2303)

    mcts_agent = MCTSAgent(num_rollouts=5, uct_c=1.414)

    while not state.is_terminal():
        if state.is_chance_node():
            print_state(state)
            print("Refilling factories...")
            state.apply_action(0)

        print_state(state)

        if state.current_player == 1:
            action = mcts_agent.search(state, num_simulations=10000)
            state.apply_action(action)
            continue

        move = input(f"Player {state.current_player} to move: ")
        if len(move) != 3:
            print("Invalid move!")
            continue

        source, color_char, line = tuple(move.upper())
        if source not in ["C"] + list(map(str, range(6))):
            print("Source must be C or a number between 0 and 5!")
            continue
        if color_char not in ["U", "Y", "R", "B", "W"]:
            print("Color must be U, Y, R, B, or W!")
            continue
        if line not in ["F"] + list(map(str, range(1, 6))):
            print("Line must be F or a number between 1 and 5!")
            continue

        source_id = int(source) if source != "C" else 0
        color = CHAR_TO_COLOR[color_char]
        line_id = int(line) - 1 if line != "F" else 5

        action = source_id * 30 + color * 6 + line_id
        if action not in state.legal_actions(state.current_player):
            print("Illegal move!")
            continue

        state.apply_action(action)

    print_state(state)


if __name__ == "__main__":
    main()
