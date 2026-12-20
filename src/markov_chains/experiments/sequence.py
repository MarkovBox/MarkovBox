def miditonumber(number):
    return (number-24) % 12

def notes(song):
    sequence = []
    for track in song.song.tracks:
        for n in track.notes:
            sequence.append((miditonumber(n.pitch), n.duration))

    return sequence

def intervals(song):
    sequence = []
    for track in song.song.tracks:
        lastpitch = None
        for n in track.notes:
            if lastpitch is not None:
                sequence.append((n.pitch - lastpitch, n.duration))
            lastpitch = n.pitch

    return sequence

def chords(song):
    pass


