from typing import Dict, Optional

from azul_engine import AzulState, TileColor, TileGroup

_TILE_COLOR_NAME = {
    TileColor.STARTING_PLAYER_MARKER: 'first-player',
    TileColor.BLUE: 'blue',
    TileColor.YELLOW: 'yellow',
    TileColor.RED: 'red',
    TileColor.BLACK: 'black',
    TileColor.WHITE: 'cyan'
}

_COLOR_INDEX = {
    'blue': 0, 'yellow': 1, 'red': 2, 'black': 3, 'cyan': 4
}


class IllegalMoveException(Exception):
    pass


class AzulEngine:
    def __init__(self, num_players: int, seed: Optional[int] = None):
        self.state = AzulState(num_players, seed)

    def get_state_json(self) -> dict:
        def tile_group_to_dict(tile_group: TileGroup):
            return {_TILE_COLOR_NAME[color]: count for color, count in tile_group.to_dict().items()}

        center_pool = tile_group_to_dict(self.state.center)
        if not self.state.starting_player_marker_claimed:
            center_pool['first-player'] = 1
        factories = [tile_group_to_dict(factory) for factory in self.state.factories]
        player_boards = [{
            'score': board.score,
            'pattern_lines': [{
                'color': _TILE_COLOR_NAME[line.color] if line.color != -1 else None,
                'count': line.count
            } for line in board.pattern_lines],
            'floor_line': [_TILE_COLOR_NAME[color] for color in board.floor_line],
            'wall': board.wall.tolist()
        } for board in self.state.player_boards]

        return {
            'current_player_index': self.state.current_player,
            'center_pool': center_pool,
            'factories': factories,
            'players': player_boards,
        }

    @property
    def current_player(self):
        return self.state.current_player

    def apply_action(self, action):
        source_id = 0 if action['source'] == 'center' else int(action['source'].split('_')[1]) + 1
        color_id = _COLOR_INDEX[action['color']]

        action = source_id * 30 + color_id * 6 + action['destination']
        if action not in self.state.legal_actions(self.state.current_player):
            raise IllegalMoveException

        self.state.apply_action(action)
        if self.state.is_chance_node():
            self.state.apply_action(0)
