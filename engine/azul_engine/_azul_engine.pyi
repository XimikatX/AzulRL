import enum
import numpy as np
from typing import List, Dict, Optional


NUM_COLORS: int
WALL_SIZE: int
NUM_FACTORIES: int
FLOOR_CAPACITY: int
MAX_PLAYERS: int


class TileColor(enum.IntEnum):
    NONE: int
    BLUE: int
    YELLOW: int
    RED: int
    BLACK: int
    WHITE: int
    STARTING_PLAYER_MARKER: int


REGULAR_COLORS: List[TileColor]


class TileGroup:
    def __init__(self) -> None: ...

    def get_count(self, color: TileColor) -> int: ...

    def is_empty(self) -> bool: ...

    def to_dict(self) -> Dict[TileColor, int]: ...


class PatternLine:
    @property
    def color(self) -> TileColor: ...

    @property
    def count(self) -> int: ...


class PlayerBoard:
    @property
    def score(self) -> int: ...

    @property
    def pattern_lines(self) -> List[PatternLine]: ...

    @property
    def wall(self) -> np.ndarray: ...

    @property
    def floor_line(self) -> List[TileColor]: ...


class AzulState:
    def __init__(self, num_players: int, seed: Optional[int] = None) -> None: ...

    def reset(self, seed: Optional[int] = None) -> None: ...

    def apply_action(self, action: int) -> None: ...

    def legal_actions(self, player_id: int) -> List[int]: ...

    @property
    def observation_size(self) -> int: ...

    def observe(self, player, array: np.ndarray) -> None: ...

    def is_chance_node(self) -> bool: ...

    def is_terminal(self) -> bool: ...

    @property
    def num_players(self) -> int: ...

    @property
    def current_player(self) -> int: ...

    @property
    def bag(self) -> TileGroup: ...

    @property
    def discard(self) -> TileGroup: ...

    @property
    def center(self) -> TileGroup: ...

    @property
    def factories(self) -> List[TileGroup]: ...

    @property
    def starting_player_marker_claimed(self) -> bool: ...

    @property
    def player_boards(self) -> List[PlayerBoard]: ...


class MCTSAgent:
    def __init__(self, num_rollouts: int, uct_c: float) -> None: ...

    def search(self, state: AzulState, num_simulations: int) -> int: ...
