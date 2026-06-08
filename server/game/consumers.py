import json
import random

from channels.db import database_sync_to_async
from channels.generic.websocket import AsyncWebsocketConsumer
from sympy.physics.units.definitions.unit_definitions import statampere

from .azul_wrapper import AzulEngine, IllegalMoveException

active_lobbies = {}


class AzulConsumer(AsyncWebsocketConsumer):
    async def connect(self):
        self.session_key = self.scope['session'].session_key
        self.lobby_id = self.scope['url_route']['kwargs']['lobby_id']
        self.room_group_name = f'lobby_{self.lobby_id}'

        print(f"WS: Lobby '{self.lobby_id}' requested. Session: '{self.session_key}'")

        if self.lobby_id not in active_lobbies:
            host_ticket = self.scope['session'].get('host_ticket')

            if self.lobby_id != host_ticket:
                print(f"SECURITY: Blocked lobby creation for fake id {self.lobby_id}")
                await self.accept()
                await self.close(4004)
                return

            active_lobbies[self.lobby_id] = {
                'engine': None,
                'players': {self.session_key: "owner"},
                'player_order': None,
                'owner': self.session_key,
                'status': 'waiting'
            }

            del self.scope['session']['host_ticket']
            await database_sync_to_async(self.scope['session'].save)()

        await self.channel_layer.group_add(self.room_group_name, self.channel_name)
        await self.accept()

        await self.broadcast_update()

    async def disconnect(self, close_code):
        if close_code == 4004: return
        await self.channel_layer.group_discard(self.room_group_name, self.channel_name)

    async def receive(self, text_data):
        data = json.loads(text_data)
        action = data['action']
        lobby = active_lobbies.get(self.lobby_id)

        print(f"WS: Received action '{action}' from '{self.session_key}' in room '{self.lobby_id}'")

        if not lobby: return

        if action == 'change_nickname' and lobby['status'] == 'waiting':
            nickname = data.get('new_nickname', '').strip()
            if nickname and len(nickname) <= 16 and self.session_key in lobby['players']:
                lobby['players'][self.session_key] = nickname
                await self.broadcast_update()

        elif action == 'join_lobby' and lobby['status'] == 'waiting':
            nickname = data.get('nickname', '').strip()
            if (nickname and len(nickname) <= 16 and
                    len(lobby['players']) < 4 and self.session_key not in lobby['players']):
                lobby['players'][self.session_key] = nickname
                await self.broadcast_update()

        elif action == 'leave_lobby' and lobby['status'] == 'waiting':
            if self.session_key in lobby['players'] and lobby['owner'] != self.session_key:
                del lobby['players'][self.session_key]
                await self.broadcast_update()

        elif action == 'start_game' and lobby['status'] == 'waiting':
            num_players = len(lobby['players'])
            if self.session_key == lobby['owner'] and 2 <= num_players <= 4:
                lobby['player_order'] = list(lobby['players'])
                lobby['engine'] = AzulEngine(num_players)
                lobby['status'] = 'playing'
                await self.channel_layer.group_send(
                    self.room_group_name,
                    {'type': 'send_notification', 'msg': 'game_started'}
                )
                await self.broadcast_update()

        elif action == 'make_move' and lobby['status'] == 'playing':
            engine = lobby['engine']
            if self.session_key != lobby['player_order'][engine.current_player]:
                print(f"SECURITY: Blocked illegal move for player {self.session_key}")
            try:
                engine.apply_action(data)
            except IllegalMoveException:
                print(f"SECURITY: Illegal move {data} for player {self.session_key}")
            await self.broadcast_update()

    async def broadcast_update(self):
        lobby = active_lobbies[self.lobby_id]

        state_dict = lobby.copy()
        state_dict.pop('engine')
        state_dict.update({'id': self.lobby_id})
        if lobby['status'] == 'playing' and lobby['engine']:
            game_state = lobby['engine'].get_state_json()
            for i, player_id in enumerate(lobby['player_order']):
                game_state['players'][i]['name'] = lobby['players'][player_id]
            state_dict['game_state'] = game_state

        await self.channel_layer.group_send(
            self.room_group_name,
            {'type': 'send_update', 'state': state_dict}
        )

    async def send_update(self, event):
        state = event['state']
        game_state = state.get('game_state')

        if game_state:
            if self.session_key in state['players']:
                my_index = state['player_order'].index(self.session_key) \
                    if self.session_key in state['players'] \
                    else None
                game_state['players'] = game_state['players'][my_index:] + game_state['players'][:my_index]
                game_state['is_my_turn'] = my_index == game_state['current_player_index']
                game_state['current_player_index'] = ((game_state['current_player_index'] - my_index) %
                                                      len(state['players']))
            else:
                game_state['is_my_turn'] = False
            game_state['current_player_name'] = state['players'][
                state['player_order'][game_state['current_player_index']]]

        state_dict = {
            'lobby_info': {
                'id': state['id'],
                'players': list(state['players'].values()),
                'my_nickname': state['players'].get(self.session_key),
                'is_my_client_owner': self.session_key == state['owner'],
                'status': state['status']
            },
            'game_state': game_state
        }

        await self.send(text_data=json.dumps({
            'type': 'update',
            'data': state_dict
        }))

    async def send_notification(self, event):
        await self.send(text_data=json.dumps({
            'type': 'notification',
            'data': event['msg']
        }))
