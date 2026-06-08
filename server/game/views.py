import uuid

from django.core.signing import b62_encode
from django.shortcuts import render, redirect


def ensure_session(request):
    if not request.session.session_key:
        request.session.create()
        request.session.save()


def index(request):
    """Handles the main page where a user creates a new lobby."""
    ensure_session(request)
    if request.method == "POST":
        lobby_id = b62_encode(uuid.uuid4().int)[:8]
        request.session['host_ticket'] = lobby_id
        request.session.save()
        return redirect('lobby', lobby_id=lobby_id)

    return render(request, 'game/index.html')


def lobby(request, lobby_id):
    ensure_session(request)
    return render(request, 'game/lobby.html', {'lobby_id': lobby_id})

def play(request, lobby_id):
    ensure_session(request)
    return render(request, 'game/play.html', {'lobby_id': lobby_id})
