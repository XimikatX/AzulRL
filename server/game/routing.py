from django.urls import re_path
from . import consumers

websocket_urlpatterns = [
    re_path(r'^ws/game/(?P<lobby_id>\w+)/$', consumers.AzulConsumer.as_asgi()),
]